// Detection, limits and the choice of decoder.
#include "imageformats.h"

#include <cstring>
#include <mutex>
#include <new>

namespace gmif
{

namespace
{
std::mutex gLimitsMutex;
Limits gLimits;

bool startsWith(Bytes b, std::size_t at, const char* s, std::size_t n)
{
    return b.n >= at + n && std::memcmp(b.p + at, s, n) == 0;
}
// a text without zero bytes in it
bool startsWith(Bytes b, std::size_t at, const char* s) { return startsWith(b, at, s, std::strlen(s)); }

// The brands of an ISO media file (AVIF, HEIC): ftyp's major brand and the compatible ones
Format isoBrand(Bytes b)
{
    if (b.n < 16 || !startsWith(b, 4, "ftyp"))
        return Unknown;
    std::size_t size = (std::size_t(b.p[0]) << 24) | (std::size_t(b.p[1]) << 16) | (std::size_t(b.p[2]) << 8) | b.p[3];
    if (size < 16 || size > b.n)
        size = b.n < 64 ? b.n : 64;
    bool heic = false;
    for (std::size_t at = 8; at + 4 <= size; at += 4)
    {
        if (at == 12)
            continue; // minor version
        const char* brands[] = {"avif", "avis"};
        for (const char* br : brands)
            if (startsWith(b, at, br))
                return Avif;
        const char* hb[] = {"heic", "heix", "heim", "heis", "hevc", "hevx", "mif1", "msf1"};
        for (const char* br : hb)
            if (startsWith(b, at, br))
                heic = true;
    }
    return heic ? Heic : Unknown;
}
} // namespace

Limits limits()
{
    std::lock_guard<std::mutex> lock(gLimitsMutex);
    return gLimits;
}
void setLimits(const Limits& l)
{
    std::lock_guard<std::mutex> lock(gLimitsMutex);
    gLimits = l;
}

Format detect(Bytes b)
{
    if (!b.p || b.n < 4)
        return Unknown;
    if (startsWith(b, 0, "\x89PNG\r\n\x1a\n"))
        return Png;
    if (b.p[0] == 0xFF && b.p[1] == 0xD8 && b.p[2] == 0xFF)
        return Jpeg;
    if (startsWith(b, 0, "GIF87a") || startsWith(b, 0, "GIF89a"))
        return Gif;
    if (startsWith(b, 0, "RIFF") && startsWith(b, 8, "WEBP"))
        return WebP;
    if ((b.p[0] == 0xFF && b.p[1] == 0x0A) || startsWith(b, 0, "\0\0\0\x0CJXL \r\n\x87\n", 12))
        return Jxl;
    if (startsWith(b, 0, "qoif"))
        return Qoi;
    if (startsWith(b, 0, "8BPS"))
        return Psd;
    if (startsWith(b, 0, "BM") && b.n >= 26)
        return Bmp;
    const Format iso = isoBrand(b);
    if (iso != Unknown)
        return iso;
    // TGA has no magic number: a plausible header (colour map type 0/1, image type 1-3 or 9-11, 8-32 bits)
    if (b.n >= 18 && b.p[1] <= 1 && (b.p[2] == 1 || b.p[2] == 2 || b.p[2] == 3 || b.p[2] == 9 || b.p[2] == 10 || b.p[2] == 11))
    {
        const int bits = b.p[16];
        const int w = b.p[12] | (b.p[13] << 8), h = b.p[14] | (b.p[15] << 8);
        if ((bits == 8 || bits == 15 || bits == 16 || bits == 24 || bits == 32) && w > 0 && h > 0)
            return Tga;
    }
    return Unknown;
}

const char* formatName(int format)
{
    static const char* names[FormatCount] = {"Unknown", "PNG", "JPEG", "GIF", "WebP", "AVIF", "HEIC", "JPEG XL", "QOI", "TGA", "PSD", "BMP"};
    return format >= 0 && format < FormatCount ? names[format] : "Unknown";
}

bool canDecode(int format)
{
    switch (format)
    {
    case Png:
    case Jpeg:
    case Gif:
    case WebP:
    case Avif:
    case Jxl:
    case Qoi:
    case Tga:
    case Psd:
    case Bmp:
        return true;
    case Heic:
        return detail::osCanDecode(Heic);
    default:
        return false;
    }
}

bool canEncode(int format) { return format == Png || format == Jpeg || format == WebP || format == Avif || format == Qoi; }

namespace detail
{
bool checkSize(const Info& i, Fail& fail)
{
    const Limits l = limits();
    if (i.width <= 0 || i.height <= 0)
        return fail.set(Damaged, "the picture has no size");
    if (i.width > l.maxWidth || i.height > l.maxHeight)
        return fail.set(TooBig, "the picture is " + std::to_string(i.width) + " x " + std::to_string(i.height) + ", over the limit of " +
                                    std::to_string(static_cast<long long>(l.maxWidth)) + " x " + std::to_string(static_cast<long long>(l.maxHeight)));
    const double pixels = double(i.width) * i.height;
    if (pixels > l.maxPixels)
        return fail.set(TooBig, "the picture has " + std::to_string(static_cast<long long>(pixels)) + " pixels, over the limit");
    if (i.frames > l.maxFrames)
        return fail.set(TooBig, "the picture has " + std::to_string(i.frames) + " frames, over the limit");
    if (pixels * 4 * (i.frames < 1 ? 1 : i.frames) > l.maxBytes)
        return fail.set(TooBig, "all frames together would need more memory than the limit");
    return true;
}

bool allocFrames(Image& img, int count, Fail& fail)
{
    try
    {
        img.frames.resize(static_cast<std::size_t>(count));
        for (auto& f : img.frames)
            f.rgba.assign(std::size_t(img.info.width) * img.info.height * 4, 0);
    }
    catch (const std::bad_alloc&)
    {
        img.frames.clear();
        return fail.set(OutOfMemory, "not enough memory for the pixels");
    }
    return true;
}
} // namespace detail

bool info(Bytes b, Info& out, Fail& fail)
{
    out = Info{};
    const Format f = detect(b);
    bool ok = false;
    try
    {
        switch (f)
        {
        case WebP: ok = detail::infoWebP(b, out, fail); break;
        case Avif: ok = detail::infoAvif(b, out, fail); break;
        case Jxl: ok = detail::infoJxl(b, out, fail); break;
        case Qoi: ok = detail::infoQoi(b, out, fail); break;
        case Heic:
            if (!detail::osCanDecode(Heic))
                return fail.set(NotSupported, "this platform can't read HEIC files (see the guide)");
            ok = detail::infoOs(b, f, out, fail);
            break;
        case Unknown: return fail.set(UnknownFormat, "not a picture format this extension knows");
        default: ok = detail::infoStb(b, f, out, fail); break;
        }
    }
    catch (const std::bad_alloc&)
    {
        return fail.set(OutOfMemory, "not enough memory");
    }
    out.format = f;
    return ok;
}

bool decode(Bytes b, int flags, Image& out, Fail& fail)
{
    out = Image{};
    const Format f = detect(b);
    bool ok = false;
    try
    {
        switch (f)
        {
        case WebP: ok = detail::decodeWebP(b, flags, out, fail); break;
        case Avif: ok = detail::decodeAvif(b, flags, out, fail); break;
        case Jxl: ok = detail::decodeJxl(b, flags, out, fail); break;
        case Qoi: ok = detail::decodeQoi(b, flags, out, fail); break;
        case Heic:
            if (!detail::osCanDecode(Heic))
                return fail.set(NotSupported, "this platform can't read HEIC files (see the guide)");
            ok = detail::decodeOs(b, f, flags, out, fail);
            break;
        case Unknown: return fail.set(UnknownFormat, "not a picture format this extension knows");
        default: ok = detail::decodeStb(b, f, flags, out, fail); break;
        }
    }
    catch (const std::bad_alloc&)
    {
        out.frames.clear();
        return fail.set(OutOfMemory, "not enough memory");
    }
    if (!ok)
    {
        out.frames.clear();
        return false;
    }
    out.info.format = f;
    out.info.frames = static_cast<int>(out.frames.size());
    if ((flags & Premultiply) && !out.premultiplied)
    {
        for (auto& fr : out.frames)
            detail::premultiply(fr.rgba.data(), fr.rgba.size() / 4);
        out.premultiplied = true;
    }
    return true;
}

} // namespace gmif
