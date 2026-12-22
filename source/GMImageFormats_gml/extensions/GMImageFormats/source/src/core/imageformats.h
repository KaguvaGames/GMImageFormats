// GMImageFormats core: reading and writing pictures. No GameMaker in here, so the tests can use it alone.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gmif
{

enum Error : int
{
    Ok = 0,
    InvalidHandle = -1,
    InvalidArgument = -2,
    UnknownFormat = -3,
    Damaged = -4,
    TooBig = -5,
    OutOfMemory = -6,
    NotSupported = -7,
    FileNotFound = -8,
    AsyncOnly = -9,
    Internal = -10
};

enum Format : int
{
    Unknown = 0,
    Png = 1,
    Jpeg = 2,
    Gif = 3,
    WebP = 4,
    Avif = 5,
    Heic = 6,
    Jxl = 7,
    Qoi = 8,
    Tga = 9,
    Psd = 10,
    Bmp = 11,
    FormatCount = 12
};

enum Flags : int
{
    Premultiply = 1,  // decode: premultiplied output; encode: the input is premultiplied
    KeepColours = 2,  // decode: no conversion to sRGB
    FirstFrameOnly = 4
};

struct Fail
{
    int code = Ok;
    std::string message;
    bool set(int c, std::string m)
    {
        code = c;
        message = std::move(m);
        return false;
    }
};

struct Limits
{
    double maxWidth = 16384, maxHeight = 16384, maxPixels = 64.0 * 1024 * 1024, maxFrames = 1000, maxBytes = 1024.0 * 1024 * 1024;
};
Limits limits();
void setLimits(const Limits& l);

struct Info
{
    Format format = Unknown;
    int width = 0, height = 0, frames = 1;
    bool alpha = false, animated = false;
    int loops = 0; // 0 = for ever
    int bitDepth = 8;
    bool icc = false, hdr = false;
};

struct Frame
{
    std::vector<std::uint8_t> rgba; // width * height * 4, the whole picture (frames are already put together)
    double milliseconds = 0;
};

struct Image
{
    Info info;
    std::vector<Frame> frames;
    bool premultiplied = false;
};

struct Bytes
{
    const std::uint8_t* p = nullptr;
    std::size_t n = 0;
};

Format detect(Bytes b);
const char* formatName(int format);
std::string libraryVersions();

bool canDecode(int format);
bool canEncode(int format);

// What the file is, without decoding its pixels
bool info(Bytes b, Info& out, Fail& fail);
// The whole picture; flags from Flags
bool decode(Bytes b, int flags, Image& out, Fail& fail);

struct EncodeOptions
{
    int format = WebP;
    int quality = 90;   // 0-100
    bool lossless = false;
    int effort = 4;     // 0-9
    bool premultiplied = false;
};
bool encode(const std::uint8_t* rgba, int width, int height, const EncodeOptions& o, std::vector<std::uint8_t>& out, Fail& fail);

// Animated WebP
class AnimEncoder
{
public:
    static std::unique_ptr<AnimEncoder> make(int width, int height, int loops, int quality, bool lossless, int effort, Fail& fail);
    virtual ~AnimEncoder() = default;
    virtual bool add(const std::uint8_t* rgba, double milliseconds, bool premultiplied, Fail& fail) = 0;
    virtual bool finish(std::vector<std::uint8_t>& out, Fail& fail) = 0;
    int width = 0, height = 0;
};

// ----- inside the core ---------------------------------------------------------------------------------------------
namespace detail
{
bool checkSize(const Info& i, Fail& fail); // against the limits
bool allocFrames(Image& img, int count, Fail& fail);

bool infoWebP(Bytes b, Info& out, Fail& fail);
bool decodeWebP(Bytes b, int flags, Image& out, Fail& fail);
bool infoAvif(Bytes b, Info& out, Fail& fail);
bool decodeAvif(Bytes b, int flags, Image& out, Fail& fail);
bool infoJxl(Bytes b, Info& out, Fail& fail);
bool decodeJxl(Bytes b, int flags, Image& out, Fail& fail);
bool infoStb(Bytes b, Format f, Info& out, Fail& fail); // png, jpeg, gif, bmp, tga, psd
bool decodeStb(Bytes b, Format f, int flags, Image& out, Fail& fail);
bool infoQoi(Bytes b, Info& out, Fail& fail);
bool decodeQoi(Bytes b, int flags, Image& out, Fail& fail);
// HEIC (and on request other formats) through the platform: WIC, ImageIO, AImageDecoder, libheif when installed
bool osCanDecode(int format);
bool infoOs(Bytes b, Format f, Info& out, Fail& fail);
bool decodeOs(Bytes b, Format f, int flags, Image& out, Fail& fail);
std::string osVersions();
const std::uint8_t* heicProbe(); // a small HEIC file (8 x 8): does the platform decode HEIC?
std::size_t heicProbeSize();

// Colours
// An ICC profile to sRGB, in place, straight alpha 8 bit RGBA. false: the profile is not understood (pixels unchanged).
bool iccToSrgb(const std::uint8_t* icc, std::size_t n, std::uint8_t* rgba, std::size_t pixels);
// Whether a profile is (near enough) sRGB already
bool iccIsSrgb(const std::uint8_t* icc, std::size_t n);
// Pixels as floats 0..1 (or more for HDR) with CICP primaries and transfer -> sRGB 8 bit. rgb: 3 floats per pixel.
void cicpToSrgb(const float* rgb, const std::uint8_t* alpha, int alphaStride, std::size_t pixels, int primaries, int transfer,
                std::uint8_t* out);
bool cicpIsSrgb(int primaries, int transfer);
void premultiply(std::uint8_t* rgba, std::size_t pixels);
void unpremultiply(std::uint8_t* rgba, std::size_t pixels);
// ICC profiles inside PNG and JPEG files (empty when there is none)
std::vector<std::uint8_t> pngIcc(Bytes b);
std::vector<std::uint8_t> jpegIcc(Bytes b);
} // namespace detail

} // namespace gmif
