// AVIF, also image sequences: libavif with aom's AV1 decoder.
#include "imageformats.h"

#include <avif/avif.h>

#include <cstring>

namespace gmif::detail
{

namespace
{
struct Dec
{
    avifDecoder* d = avifDecoderCreate();
    ~Dec()
    {
        if (d)
            avifDecoderDestroy(d);
    }
};

bool open(Dec& dec, Bytes b, Fail& fail)
{
    if (!dec.d)
        return fail.set(OutOfMemory, "not enough memory");
    dec.d->maxThreads = 1;
    dec.d->ignoreExif = AVIF_TRUE;
    dec.d->ignoreXMP = AVIF_TRUE;
    dec.d->strictFlags = AVIF_STRICT_DISABLED; // files of some phones and tools break small rules
    // libavif's own limits stay at its defaults (16384 x 16384 pixels): checkSize says TooBig for ours, after the header
    if (avifDecoderSetIOMemory(dec.d, b.p, b.n) != AVIF_RESULT_OK)
        return fail.set(OutOfMemory, "not enough memory");
    const avifResult r = avifDecoderParse(dec.d);
    if (r == AVIF_RESULT_OK)
        return true;
    if (r == AVIF_RESULT_NOT_IMPLEMENTED)
        return fail.set(NotSupported, std::string("this AVIF file uses something libavif can't read: ") + avifResultToString(r));
    if (r == AVIF_RESULT_OUT_OF_MEMORY)
        return fail.set(OutOfMemory, "not enough memory");
    return fail.set(Damaged, std::string("a damaged AVIF file: ") + avifResultToString(r) + (dec.d->diag.error[0] ? std::string(" (") + dec.d->diag.error + ")" : ""));
}

void fill(const avifDecoder* d, Info& out)
{
    const avifImage* im = d->image;
    out.format = Avif;
    out.width = static_cast<int>(im->width);
    out.height = static_cast<int>(im->height);
    out.frames = d->imageCount > 0 ? d->imageCount : 1;
    out.animated = d->imageCount > 1;
    out.alpha = d->alphaPresent != AVIF_FALSE;
    out.loops = out.animated && d->repetitionCount >= 0 ? d->repetitionCount + 1 : 0; // 0: for ever (and still pictures)
    out.bitDepth = static_cast<int>(im->depth);
    out.icc = im->icc.size > 0;
    out.hdr = im->transferCharacteristics == AVIF_TRANSFER_CHARACTERISTICS_PQ || im->transferCharacteristics == AVIF_TRANSFER_CHARACTERISTICS_HLG;
}
} // namespace

bool infoAvif(Bytes b, Info& out, Fail& fail)
{
    Dec dec;
    if (!open(dec, b, fail))
        return false;
    fill(dec.d, out);
    return true;
}

bool decodeAvif(Bytes b, int flags, Image& out, Fail& fail)
{
    Dec dec;
    if (!open(dec, b, fail))
        return false;
    fill(dec.d, out.info);
    if (flags & FirstFrameOnly)
        out.info.frames = 1;
    if (!checkSize(out.info, fail))
        return false;
    const int count = out.info.frames;
    if (!allocFrames(out, count, fail))
        return false;

    const std::size_t pixels = std::size_t(out.info.width) * out.info.height;
    for (int n = 0; n < count; ++n)
    {
        const avifResult r = avifDecoderNextImage(dec.d);
        if (r != AVIF_RESULT_OK)
        {
            if (n > 0 && r == AVIF_RESULT_NO_IMAGES_REMAINING)
            {
                out.frames.resize(n);
                break;
            }
            return fail.set(r == AVIF_RESULT_OUT_OF_MEMORY ? OutOfMemory : Damaged,
                            std::string("AVIF frame ") + std::to_string(n + 1) + ": " + avifResultToString(r));
        }
        avifImage* im = dec.d->image;
        if (int(im->width) != out.info.width || int(im->height) != out.info.height)
            return fail.set(Damaged, "the frames of the AVIF file differ in size");
        out.frames[n].milliseconds = out.info.animated ? dec.d->imageTiming.duration * 1000.0 : 0;

        const bool keep = (flags & KeepColours) != 0;
        const bool icc = im->icc.size > 0;
        const bool convertCicp = !keep && !icc && !cicpIsSrgb(im->colorPrimaries, im->transferCharacteristics);

        avifRGBImage rgb;
        avifRGBImageSetDefaults(&rgb, im);
        rgb.format = AVIF_RGB_FORMAT_RGBA;
        rgb.depth = convertCicp ? 16 : 8;
        rgb.alphaPremultiplied = AVIF_FALSE;
        if (avifRGBImageAllocatePixels(&rgb) != AVIF_RESULT_OK)
            return fail.set(OutOfMemory, "not enough memory");
        struct Free
        {
            avifRGBImage* r;
            ~Free() { avifRGBImageFreePixels(r); }
        } freeRgb{&rgb};
        const avifResult c = avifImageYUVToRGB(im, &rgb);
        if (c != AVIF_RESULT_OK)
            return fail.set(Damaged, std::string("AVIF colours: ") + avifResultToString(c));

        std::uint8_t* dst = out.frames[n].rgba.data();
        if (!convertCicp)
        {
            for (int y = 0; y < out.info.height; ++y)
                std::memcpy(dst + std::size_t(y) * out.info.width * 4, rgb.pixels + std::size_t(y) * rgb.rowBytes, std::size_t(out.info.width) * 4);
            if (icc && !keep && !iccIsSrgb(im->icc.data, im->icc.size))
                iccToSrgb(im->icc.data, im->icc.size, dst, pixels);
        }
        else
        {
            std::vector<float> f(pixels * 3);
            std::vector<std::uint8_t> a(pixels);
            for (int y = 0; y < out.info.height; ++y)
            {
                const auto* row = reinterpret_cast<const std::uint16_t*>(rgb.pixels + std::size_t(y) * rgb.rowBytes);
                for (int x = 0; x < out.info.width; ++x)
                {
                    const std::size_t i = std::size_t(y) * out.info.width + x;
                    f[i * 3 + 0] = row[x * 4 + 0] / 65535.0f;
                    f[i * 3 + 1] = row[x * 4 + 1] / 65535.0f;
                    f[i * 3 + 2] = row[x * 4 + 2] / 65535.0f;
                    a[i] = static_cast<std::uint8_t>((row[x * 4 + 3] * 255u + 32767u) / 65535u);
                }
            }
            cicpToSrgb(f.data(), a.data(), 1, pixels, im->colorPrimaries, im->transferCharacteristics, dst);
        }
    }
    return true;
}

} // namespace gmif::detail
