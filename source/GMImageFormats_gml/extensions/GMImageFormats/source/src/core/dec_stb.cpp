// PNG, JPEG, GIF (animated), BMP, TGA and PSD with stb_image; QOI with qoi.h. Colour profiles of PNG and JPEG files are read here.
#include "imageformats.h"

#include <climits>
#include <cstdlib>
#include <cstring>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_MAX_DIMENSIONS (1 << 24)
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
#if !defined(__clang__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#if defined(__clang__)
#pragma GCC diagnostic ignored "-Wcomma"
#endif
#elif defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include "stb_image.h"
#define QOI_IMPLEMENTATION
#define QOI_NO_STDIO
#include "qoi.h"
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace gmif::detail
{

namespace
{
std::uint32_t be32(const std::uint8_t* p) { return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3]; }

// GIF: frames and loop count, walking the blocks without decoding
bool gifFacts(Bytes b, int& frames, int& loops)
{
    frames = 0;
    loops = 0;
    if (b.n < 13)
        return false;
    std::size_t at = 13;
    if (b.p[10] & 0x80)
        at += 3u * (1u << ((b.p[10] & 7) + 1));
    auto skipBlocks = [&](std::size_t& i) {
        while (i < b.n)
        {
            const std::size_t n = b.p[i++];
            if (n == 0)
                return true;
            i += n;
        }
        return false;
    };
    while (at < b.n)
    {
        const std::uint8_t t = b.p[at++];
        if (t == 0x3B)
            break;
        if (t == 0x21)
        {
            if (at >= b.n)
                return frames > 0;
            const std::uint8_t label = b.p[at++];
            if (label == 0xFF && at + 12 < b.n && b.p[at] == 11 && std::memcmp(b.p + at + 1, "NETSCAPE2.0", 11) == 0 && at + 16 < b.n &&
                b.p[at + 12] >= 3 && b.p[at + 13] == 1)
            {
                const int n = b.p[at + 14] | (b.p[at + 15] << 8);
                loops = n == 0 ? 0 : n + 1;
            }
            if (!skipBlocks(at))
                return frames > 0;
        }
        else if (t == 0x2C)
        {
            if (at + 9 > b.n)
                return frames > 0;
            const std::uint8_t packed = b.p[at + 8];
            at += 9;
            if (packed & 0x80)
                at += 3u * (1u << ((packed & 7) + 1));
            ++at; // LZW minimum code size
            if (!skipBlocks(at))
                return ++frames > 0;
            ++frames;
        }
        else
            break;
    }
    return frames > 0;
}

bool pngHasChunk(Bytes b, const char* type)
{
    for (std::size_t at = 8; at + 12 <= b.n;)
    {
        const std::uint32_t len = be32(b.p + at);
        if (std::memcmp(b.p + at + 4, type, 4) == 0)
            return true;
        if (std::memcmp(b.p + at + 4, "IDAT", 4) == 0 || len > b.n)
            return false;
        at += 12 + std::size_t(len);
    }
    return false;
}

void applyIcc(const std::vector<std::uint8_t>& icc, Image& out)
{
    if (icc.empty() || iccIsSrgb(icc.data(), icc.size()))
        return;
    for (auto& f : out.frames)
        iccToSrgb(icc.data(), icc.size(), f.rgba.data(), f.rgba.size() / 4);
}

struct StbFree
{
    void* p;
    ~StbFree() { stbi_image_free(p); }
};
} // namespace

std::vector<std::uint8_t> pngIcc(Bytes b)
{
    std::vector<std::uint8_t> out;
    for (std::size_t at = 8; at + 12 <= b.n;)
    {
        const std::uint32_t len = be32(b.p + at);
        if (len > b.n - at - 12)
            break;
        const std::uint8_t* data = b.p + at + 8;
        if (std::memcmp(b.p + at + 4, "iCCP", 4) == 0)
        {
            std::size_t name = 0;
            while (name < len && name < 80 && data[name])
                ++name;
            if (name + 2 < len && data[name + 1] == 0)
            {
                int n = 0;
                char* raw = stbi_zlib_decode_malloc(reinterpret_cast<const char*>(data + name + 2), static_cast<int>(len - name - 2), &n);
                if (raw && n > 0 && n < (64 << 20))
                    out.assign(raw, raw + n);
                STBI_FREE(raw);
            }
            break;
        }
        if (std::memcmp(b.p + at + 4, "IDAT", 4) == 0)
            break;
        at += 12 + std::size_t(len);
    }
    return out;
}

std::vector<std::uint8_t> jpegIcc(Bytes b)
{
    // APP2 "ICC_PROFILE\0" + sequence number + count, in pieces of up to 64 KB
    std::vector<std::vector<std::uint8_t>> parts;
    for (std::size_t at = 2; at + 4 <= b.n;)
    {
        if (b.p[at] != 0xFF)
            break;
        const std::uint8_t m = b.p[at + 1];
        if (m == 0xD9 || m == 0xDA)
            break;
        const std::size_t len = (std::size_t(b.p[at + 2]) << 8) | b.p[at + 3];
        if (len < 2 || at + 2 + len > b.n)
            break;
        if (m == 0xE2 && len >= 16 && std::memcmp(b.p + at + 4, "ICC_PROFILE\0", 12) == 0)
        {
            const int seq = b.p[at + 16], count = b.p[at + 17];
            if (seq >= 1 && seq <= count)
            {
                if (parts.size() < std::size_t(count))
                    parts.resize(count);
                parts[seq - 1].assign(b.p + at + 18, b.p + at + 2 + len);
            }
        }
        at += 2 + len;
    }
    std::vector<std::uint8_t> out;
    for (auto& p : parts)
    {
        if (p.empty())
            return {};
        out.insert(out.end(), p.begin(), p.end());
    }
    return out;
}

bool infoStb(Bytes b, Format f, Info& out, Fail& fail)
{
    if (b.n > INT_MAX)
        return fail.set(TooBig, "the file is over 2 GB");
    int w = 0, h = 0, comp = 0;
    if (!stbi_info_from_memory(b.p, static_cast<int>(b.n), &w, &h, &comp))
        return fail.set(Damaged, std::string("a damaged or unsupported ") + formatName(f) + " file (" + stbi_failure_reason() + ")");
    out.format = f;
    out.width = w;
    out.height = h;
    out.alpha = comp == 2 || comp == 4;
    out.bitDepth = stbi_is_16_bit_from_memory(b.p, static_cast<int>(b.n)) ? 16 : 8;
    if (f == Png)
    {
        out.alpha = out.alpha || pngHasChunk(b, "tRNS");
        out.icc = pngHasChunk(b, "iCCP");
    }
    if (f == Jpeg)
        out.icc = !jpegIcc(b).empty();
    if (f == Gif)
    {
        int frames = 1, loops = 0;
        if (gifFacts(b, frames, loops))
        {
            out.frames = frames;
            out.animated = frames > 1;
            out.loops = loops;
        }
        out.alpha = true; // GIF frames may leave holes; stb gives RGBA
    }
    return true;
}

bool decodeStb(Bytes b, Format f, int flags, Image& out, Fail& fail)
{
    if (!infoStb(b, f, out.info, fail))
        return false;
    if (flags & FirstFrameOnly)
        out.info.frames = 1;
    if (!checkSize(out.info, fail))
        return false;
    const std::size_t bytes = std::size_t(out.info.width) * out.info.height * 4;
    if (f == Gif && out.info.frames > 1)
    {
        int* delays = nullptr;
        int w = 0, h = 0, z = 0, comp = 0;
        stbi_uc* px = stbi_load_gif_from_memory(b.p, static_cast<int>(b.n), &delays, &w, &h, &z, &comp, 4);
        StbFree a{px}, d{delays};
        if (!px)
            return fail.set(Damaged, std::string("a damaged GIF file (") + stbi_failure_reason() + ")");
        if (w != out.info.width || h != out.info.height || z < 1)
            return fail.set(Damaged, "a damaged GIF file");
        const int count = z < out.info.frames ? z : out.info.frames;
        if (!allocFrames(out, count, fail))
            return false;
        for (int i = 0; i < count; ++i)
        {
            std::memcpy(out.frames[i].rgba.data(), px + bytes * i, bytes);
            // browsers show very short GIF delays as 100 ms
            const int ms = delays ? delays[i] : 100;
            out.frames[i].milliseconds = ms <= 10 ? 100 : ms;
        }
        return true;
    }
    int w = 0, h = 0, comp = 0;
    stbi_uc* px = stbi_load_from_memory(b.p, static_cast<int>(b.n), &w, &h, &comp, 4);
    StbFree a{px};
    if (!px)
        return fail.set(Damaged, std::string("a damaged or unsupported ") + formatName(f) + " file (" + stbi_failure_reason() + ")");
    if (w != out.info.width || h != out.info.height)
        return fail.set(Damaged, "a damaged picture");
    out.info.frames = 1;
    if (!allocFrames(out, 1, fail))
        return false;
    std::memcpy(out.frames[0].rgba.data(), px, bytes);
    if (!(flags & KeepColours))
    {
        if (f == Png)
            applyIcc(pngIcc(b), out);
        else if (f == Jpeg)
            applyIcc(jpegIcc(b), out);
    }
    return true;
}

bool infoQoi(Bytes b, Info& out, Fail& fail)
{
    if (b.n < 14 + 8)
        return fail.set(Damaged, "a damaged QOI file");
    out.format = Qoi;
    out.width = static_cast<int>(be32(b.p + 4));
    out.height = static_cast<int>(be32(b.p + 8));
    out.alpha = b.p[12] == 4;
    if (out.width <= 0 || out.height <= 0 || (b.p[12] != 3 && b.p[12] != 4))
        return fail.set(Damaged, "a damaged QOI file");
    return true;
}

bool decodeQoi(Bytes b, int flags, Image& out, Fail& fail)
{
    (void)flags;
    if (!infoQoi(b, out.info, fail) || !checkSize(out.info, fail))
        return false;
    if (b.n > INT_MAX)
        return fail.set(TooBig, "the file is over 2 GB");
    qoi_desc desc;
    void* px = qoi_decode(b.p, static_cast<int>(b.n), &desc, 4);
    if (!px)
        return fail.set(Damaged, "a damaged QOI file");
    struct Free
    {
        void* p;
        ~Free() { std::free(p); }
    } fr{px};
    if (!allocFrames(out, 1, fail))
        return false;
    std::memcpy(out.frames[0].rgba.data(), px, out.frames[0].rgba.size());
    return true;
}

} // namespace gmif::detail
