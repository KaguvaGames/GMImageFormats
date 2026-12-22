// Writing: WebP (also animated) with libwebp, AVIF with libavif + aom, PNG and JPEG with stb_image_write, QOI with qoi.h.
#include "imageformats.h"

#include <avif/avif.h>
#include <webp/encode.h>
#include <webp/mux.h>

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wcast-qual"
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wold-style-cast"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wcomma"
#elif defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include "stb_image_write.h"
#include "qoi.h"
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace gmif
{

namespace
{
using Out = std::vector<std::uint8_t>;

void sink(void* ctx, void* data, int size)
{
    auto* o = static_cast<Out*>(ctx);
    const auto* p = static_cast<const std::uint8_t*>(data);
    o->insert(o->end(), p, p + size);
}

int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

bool hasAlpha(const std::uint8_t* rgba, std::size_t pixels)
{
    for (std::size_t i = 0; i < pixels; ++i)
        if (rgba[i * 4 + 3] != 255)
            return true;
    return false;
}

bool webpConfig(WebPConfig& c, int quality, bool lossless, int effort, Fail& fail)
{
    if (!WebPConfigInit(&c))
        return fail.set(Internal, "libwebp doesn't match its header");
    c.lossless = lossless ? 1 : 0;
    c.quality = static_cast<float>(clampi(quality, 0, 100));
    c.method = clampi((effort * 6 + 4) / 9, 0, 6);
    c.exact = lossless ? 1 : 0; // lossless: also the colour under see-through pixels stays
    c.thread_level = 0;
    if (lossless)
        WebPConfigLosslessPreset(&c, clampi((effort * 9 + 4) / 9, 0, 9));
    if (!WebPValidateConfig(&c))
        return fail.set(InvalidArgument, "the WebP settings are not valid");
    return true;
}

const char* webpError(WebPEncodingError e)
{
    switch (e)
    {
    case VP8_ENC_ERROR_OUT_OF_MEMORY:
    case VP8_ENC_ERROR_BITSTREAM_OUT_OF_MEMORY: return "not enough memory";
    case VP8_ENC_ERROR_BAD_DIMENSION: return "the picture is too large for WebP (16383 x 16383 at most)";
    default: return "WebP encoding failed";
    }
}

bool encodeWebP(const std::uint8_t* rgba, int w, int h, const EncodeOptions& o, Out& out, Fail& fail)
{
    if (w > WEBP_MAX_DIMENSION || h > WEBP_MAX_DIMENSION)
        return fail.set(TooBig, "WebP pictures can be 16383 x 16383 at most");
    WebPConfig c;
    if (!webpConfig(c, o.quality, o.lossless, o.effort, fail))
        return false;
    WebPPicture pic;
    if (!WebPPictureInit(&pic))
        return fail.set(Internal, "libwebp doesn't match its header");
    pic.use_argb = 1;
    pic.width = w;
    pic.height = h;
    if (!WebPPictureImportRGBA(&pic, rgba, w * 4))
    {
        WebPPictureFree(&pic);
        return fail.set(OutOfMemory, "not enough memory");
    }
    WebPMemoryWriter wr;
    WebPMemoryWriterInit(&wr);
    pic.writer = WebPMemoryWrite;
    pic.custom_ptr = &wr;
    const int ok = WebPEncode(&c, &pic);
    const WebPEncodingError err = pic.error_code;
    WebPPictureFree(&pic);
    if (!ok)
    {
        WebPMemoryWriterClear(&wr);
        return fail.set(err == VP8_ENC_ERROR_OUT_OF_MEMORY ? OutOfMemory : Internal, webpError(err));
    }
    out.assign(wr.mem, wr.mem + wr.size);
    WebPMemoryWriterClear(&wr);
    return true;
}

bool encodeAvif(const std::uint8_t* rgba, int w, int h, const EncodeOptions& o, Out& out, Fail& fail)
{
    const bool alpha = hasAlpha(rgba, std::size_t(w) * h);
    avifImage* im = avifImageCreate(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), 8,
                                    o.lossless ? AVIF_PIXEL_FORMAT_YUV444 : (o.quality >= 90 ? AVIF_PIXEL_FORMAT_YUV444 : AVIF_PIXEL_FORMAT_YUV420));
    if (!im)
        return fail.set(OutOfMemory, "not enough memory");
    struct DelIm
    {
        avifImage* i;
        ~DelIm() { avifImageDestroy(i); }
    } di{im};
    im->colorPrimaries = AVIF_COLOR_PRIMARIES_BT709;
    im->transferCharacteristics = AVIF_TRANSFER_CHARACTERISTICS_SRGB;
    im->matrixCoefficients = o.lossless ? AVIF_MATRIX_COEFFICIENTS_IDENTITY : AVIF_MATRIX_COEFFICIENTS_BT601;
    im->yuvRange = AVIF_RANGE_FULL;

    avifRGBImage rgb;
    avifRGBImageSetDefaults(&rgb, im);
    rgb.format = AVIF_RGB_FORMAT_RGBA;
    rgb.depth = 8;
    rgb.pixels = const_cast<std::uint8_t*>(rgba);
    rgb.rowBytes = static_cast<std::uint32_t>(w * 4);
    rgb.ignoreAlpha = alpha ? AVIF_FALSE : AVIF_TRUE;
    if (avifImageRGBToYUV(im, &rgb) != AVIF_RESULT_OK)
        return fail.set(OutOfMemory, "not enough memory");

    avifEncoder* enc = avifEncoderCreate();
    if (!enc)
        return fail.set(OutOfMemory, "not enough memory");
    struct DelEnc
    {
        avifEncoder* e;
        ~DelEnc() { avifEncoderDestroy(e); }
    } de{enc};
    enc->codecChoice = AVIF_CODEC_CHOICE_AOM;
    enc->maxThreads = 1;
    enc->speed = clampi(10 - o.effort, 0, 10);
    enc->quality = o.lossless ? AVIF_QUALITY_LOSSLESS : clampi(o.quality, 0, 100);
    enc->qualityAlpha = o.lossless ? AVIF_QUALITY_LOSSLESS : clampi(o.quality + 10, 0, 100);
    avifRWData data = AVIF_DATA_EMPTY;
    const avifResult r = avifEncoderWrite(enc, im, &data);
    if (r != AVIF_RESULT_OK)
    {
        avifRWDataFree(&data);
        return fail.set(r == AVIF_RESULT_OUT_OF_MEMORY ? OutOfMemory : Internal, std::string("AVIF encoding failed: ") + avifResultToString(r));
    }
    out.assign(data.data, data.data + data.size);
    avifRWDataFree(&data);
    return true;
}

std::mutex gPngLevel; // stb_image_write keeps the level in a global

bool encodeStb(const std::uint8_t* rgba, int w, int h, const EncodeOptions& o, Out& out, Fail& fail)
{
    int ok = 0;
    if (o.format == Png)
    {
        if (double(w) * 4 > INT_MAX)
            return fail.set(TooBig, "the picture is too wide");
        std::lock_guard<std::mutex> lock(gPngLevel);
        stbi_write_png_compression_level = clampi(o.effort + 1, 1, 9);
        ok = stbi_write_png_to_func(sink, &out, w, h, 4, rgba, w * 4);
    }
    else
    {
        if (w > 65535 || h > 65535)
            return fail.set(TooBig, "JPEG pictures can be 65535 x 65535 at most");
        ok = stbi_write_jpg_to_func(sink, &out, w, h, 4, rgba, clampi(o.quality, 1, 100));
    }
    if (!ok)
        return fail.set(OutOfMemory, std::string(formatName(o.format)) + " encoding failed");
    return true;
}

bool encodeQoi(const std::uint8_t* rgba, int w, int h, Out& out, Fail& fail)
{
    qoi_desc d{static_cast<unsigned>(w), static_cast<unsigned>(h), static_cast<unsigned char>(hasAlpha(rgba, std::size_t(w) * h) ? 4 : 3), QOI_SRGB};
    std::vector<std::uint8_t> src;
    const void* in = rgba;
    if (d.channels == 3)
    {
        src.resize(std::size_t(w) * h * 3);
        for (std::size_t i = 0, n = std::size_t(w) * h; i < n; ++i)
            std::memcpy(&src[i * 3], rgba + i * 4, 3);
        in = src.data();
    }
    int len = 0;
    void* p = qoi_encode(in, &d, &len);
    if (!p)
        return fail.set(TooBig, "QOI encoding failed (the picture is too large)");
    out.assign(static_cast<std::uint8_t*>(p), static_cast<std::uint8_t*>(p) + len);
    std::free(p);
    return true;
}
} // namespace

bool encode(const std::uint8_t* rgba, int w, int h, const EncodeOptions& o, std::vector<std::uint8_t>& out, Fail& fail)
{
    out.clear();
    if (w <= 0 || h <= 0 || !rgba)
        return fail.set(InvalidArgument, "the picture has no size");
    const Limits l = limits();
    if (w > l.maxWidth || h > l.maxHeight || double(w) * h > l.maxPixels)
        return fail.set(TooBig, "the picture is larger than the limits");
    if (!canEncode(o.format))
        return fail.set(NotSupported, std::string("this extension can't write ") + formatName(o.format) + " files");
    try
    {
        std::vector<std::uint8_t> straight;
        if (o.premultiplied)
        {
            straight.assign(rgba, rgba + std::size_t(w) * h * 4);
            detail::unpremultiply(straight.data(), std::size_t(w) * h);
            rgba = straight.data();
        }
        switch (o.format)
        {
        case WebP: return encodeWebP(rgba, w, h, o, out, fail);
        case Avif: return encodeAvif(rgba, w, h, o, out, fail);
        case Qoi: return encodeQoi(rgba, w, h, out, fail);
        default: return encodeStb(rgba, w, h, o, out, fail);
        }
    }
    catch (const std::bad_alloc&)
    {
        out.clear();
        return fail.set(OutOfMemory, "not enough memory");
    }
}

// ---------------------------------------------------------------------------------------------------------------------

namespace
{
class WebPAnim final : public AnimEncoder
{
public:
    WebPAnimEncoder* enc = nullptr;
    WebPConfig config{};
    double time = 0;
    int frames = 0;
    ~WebPAnim() override
    {
        if (enc)
            WebPAnimEncoderDelete(enc);
    }
    bool add(const std::uint8_t* rgba, double ms, bool premultiplied, Fail& fail) override
    {
        if (!enc)
            return fail.set(InvalidHandle, "the animation is finished");
        if (frames >= limits().maxFrames)
            return fail.set(TooBig, "more frames than the limit");
        std::vector<std::uint8_t> straight;
        if (premultiplied)
        {
            straight.assign(rgba, rgba + std::size_t(width) * height * 4);
            detail::unpremultiply(straight.data(), std::size_t(width) * height);
            rgba = straight.data();
        }
        WebPPicture pic;
        if (!WebPPictureInit(&pic))
            return fail.set(Internal, "libwebp doesn't match its header");
        pic.use_argb = 1;
        pic.width = width;
        pic.height = height;
        if (!WebPPictureImportRGBA(&pic, rgba, width * 4))
        {
            WebPPictureFree(&pic);
            return fail.set(OutOfMemory, "not enough memory");
        }
        const int ok = WebPAnimEncoderAdd(enc, &pic, static_cast<int>(time), &config);
        WebPPictureFree(&pic);
        if (!ok)
            return fail.set(Internal, std::string("WebP animation: ") + WebPAnimEncoderGetError(enc));
        time += ms < 1 ? 1 : ms;
        ++frames;
        return true;
    }
    bool finish(std::vector<std::uint8_t>& out, Fail& fail) override
    {
        if (!enc)
            return fail.set(InvalidHandle, "the animation is finished");
        if (frames == 0)
            return fail.set(InvalidArgument, "the animation has no frame");
        WebPData data;
        WebPDataInit(&data);
        const bool ok = WebPAnimEncoderAdd(enc, nullptr, static_cast<int>(time), nullptr) && WebPAnimEncoderAssemble(enc, &data);
        if (!ok)
        {
            WebPDataClear(&data);
            return fail.set(Internal, std::string("WebP animation: ") + WebPAnimEncoderGetError(enc));
        }
        out.assign(data.bytes, data.bytes + data.size);
        WebPDataClear(&data);
        WebPAnimEncoderDelete(enc);
        enc = nullptr;
        return true;
    }
};
} // namespace

std::unique_ptr<AnimEncoder> AnimEncoder::make(int width, int height, int loops, int quality, bool lossless, int effort, Fail& fail)
{
    if (width <= 0 || height <= 0)
    {
        fail.set(InvalidArgument, "the animation has no size");
        return nullptr;
    }
    if (width > WEBP_MAX_DIMENSION || height > WEBP_MAX_DIMENSION || double(width) * height > limits().maxPixels)
    {
        fail.set(TooBig, "the animation is too large");
        return nullptr;
    }
    auto a = std::make_unique<WebPAnim>();
    a->width = width;
    a->height = height;
    if (!webpConfig(a->config, quality, lossless, effort, fail))
        return nullptr;
    WebPAnimEncoderOptions opt;
    if (!WebPAnimEncoderOptionsInit(&opt))
    {
        fail.set(Internal, "libwebp doesn't match its header");
        return nullptr;
    }
    opt.anim_params.loop_count = loops < 0 ? 0 : loops;
    opt.allow_mixed = lossless ? 0 : 1;
    a->enc = WebPAnimEncoderNew(width, height, &opt);
    if (!a->enc)
    {
        fail.set(OutOfMemory, "not enough memory");
        return nullptr;
    }
    return a;
}

} // namespace gmif
