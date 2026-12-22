// HEIC through the platform, as HEVC is held by patents and libheif is LGPL:
//  - Windows: WIC, with Microsoft's "HEIF Image Extensions" and "HEVC Video Extensions" from the Store
//  - macOS / iOS: ImageIO
//  - Android 11+: AImageDecoder (libjnigraphics, loaded when needed)
//  - Linux: libheif, when the system has it (loaded when needed, never shipped)
//  - HTML5: the browser (GMImageFormats.js), Safari only
// Whether it really works is found out once by decoding a tiny HEIC file (heic_probe.h).
#include "imageformats.h"

#include "heic_probe.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <type_traits>
#include <utility>

#if defined(_WIN32)
#include <wincodec.h>
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#elif defined(__ANDROID__) || defined(__linux__)
#include <dlfcn.h>
#endif

namespace gmif::detail
{

namespace
{
bool probe();

std::once_flag gProbeOnce;
bool gProbed = false;
std::string gProbeWhy; // why the probe failed: shown by image_format_library_versions
} // namespace

#if defined(__EMSCRIPTEN__)
extern "C" int gmif_js_heic(); // tools/web/bridge.js: 1 when this browser has shown that it decodes HEIC
#endif

bool osCanDecode(int format)
{
    if (format != Heic)
        return false;
#if defined(__EMSCRIPTEN__)
    return gmif_js_heic() != 0;
#endif
    std::call_once(gProbeOnce, [] { gProbed = probe(); });
    return gProbed;
}

// =====================================================================================================================
#if defined(_WIN32)

namespace
{
template <class T> struct Com
{
    T* p = nullptr;
    ~Com()
    {
        if (p)
            p->Release();
    }
    T** operator&() { return &p; }
    T* operator->() const { return p; }
};

std::string hresult(HRESULT hr)
{
    char s[24];
    std::snprintf(s, sizeof s, " (0x%08lX)", static_cast<unsigned long>(hr));
    return s;
}

struct ComInit
{
    bool uninit = false;
    ComInit()
    {
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        uninit = hr == S_OK || hr == S_FALSE;
    }
    ~ComInit()
    {
        if (uninit)
            CoUninitialize();
    }
};

bool run(Bytes b, int flags, Info& info, Image* img, Fail& fail)
{
    ComInit com;
    Com<IWICImagingFactory> f;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    if (FAILED(hr))
        return fail.set(NotSupported, "WIC is not there" + hresult(hr));
    Com<IWICStream> s;
    if (b.n > 0xFFFFFFFFu || FAILED(f->CreateStream(&s)) || FAILED(s->InitializeFromMemory(const_cast<BYTE*>(b.p), static_cast<DWORD>(b.n))))
        return fail.set(OutOfMemory, "not enough memory");
    Com<IWICBitmapDecoder> d;
    hr = f->CreateDecoderFromStream(s.p, nullptr, WICDecodeMetadataCacheOnDemand, &d);
    if (FAILED(hr))
        return fail.set(hr == WINCODEC_ERR_COMPONENTNOTFOUND ? NotSupported : Damaged,
                        hr == WINCODEC_ERR_COMPONENTNOTFOUND ? "Windows can't read HEIC: install \"HEIF Image Extensions\" and \"HEVC Video Extensions\" from the Microsoft Store"
                                                             : "Windows couldn't read the HEIC file" + hresult(hr));
    UINT count = 0;
    d->GetFrameCount(&count);
    Com<IWICBitmapFrameDecode> fr;
    if (count == 0 || FAILED(d->GetFrame(0, &fr)))
        return fail.set(Damaged, "the HEIC file has no picture");
    UINT w = 0, h = 0;
    fr->GetSize(&w, &h);
    WICPixelFormatGUID pf;
    fr->GetPixelFormat(&pf);
    info.format = Heic;
    info.width = static_cast<int>(w);
    info.height = static_cast<int>(h);
    info.frames = 1;
    info.alpha = IsEqualGUID(pf, GUID_WICPixelFormat32bppBGRA) || IsEqualGUID(pf, GUID_WICPixelFormat32bppRGBA) ||
                 IsEqualGUID(pf, GUID_WICPixelFormat32bppPBGRA) || IsEqualGUID(pf, GUID_WICPixelFormat64bppRGBA);
    if (!img)
        return true;
    if (!checkSize(info, fail))
        return false;
    img->info = info;
    if (!allocFrames(*img, 1, fail))
        return false;
    // the whole picture as an explicit rectangle (some decoders refuse a null one), first as RGBA, then as BGRA (swapped here)
    const WICRect all{0, 0, static_cast<INT>(w), static_cast<INT>(h)};
    std::uint8_t* px = img->frames[0].rgba.data();
    const GUID targets[2] = {GUID_WICPixelFormat32bppRGBA, GUID_WICPixelFormat32bppBGRA};
    for (int k = 0; k < 2; ++k)
    {
        Com<IWICFormatConverter> c;
        hr = f->CreateFormatConverter(&c);
        if (SUCCEEDED(hr))
            hr = c->Initialize(fr.p, targets[k], WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
        if (SUCCEEDED(hr))
            hr = c->CopyPixels(&all, w * 4, w * h * 4, px);
        if (SUCCEEDED(hr))
        {
            if (k == 1)
                for (std::size_t i = 0, n = std::size_t(w) * h * 4; i < n; i += 4)
                    std::swap(px[i], px[i + 2]);
            break;
        }
    }
    if (FAILED(hr))
        return fail.set(NotSupported, "Windows couldn't decode the HEIC picture (is \"HEVC Video Extensions\" installed?)" + hresult(hr));
    // a colour profile
    if (!(flags & KeepColours))
    {
        UINT n = 0;
        if (SUCCEEDED(fr->GetColorContexts(0, nullptr, &n)) && n > 0 && n < 16)
        {
            IWICColorContext* ctx[16] = {};
            for (UINT i = 0; i < n; ++i)
                f->CreateColorContext(&ctx[i]);
            UINT got = 0;
            if (SUCCEEDED(fr->GetColorContexts(n, ctx, &got)))
                for (UINT i = 0; i < got; ++i)
                {
                    WICColorContextType t;
                    UINT size = 0;
                    if (ctx[i] && SUCCEEDED(ctx[i]->GetType(&t)) && t == WICColorContextProfile && SUCCEEDED(ctx[i]->GetProfileBytes(0, nullptr, &size)) && size)
                    {
                        std::vector<std::uint8_t> icc(size);
                        if (SUCCEEDED(ctx[i]->GetProfileBytes(size, icc.data(), &size)) && !iccIsSrgb(icc.data(), icc.size()))
                            iccToSrgb(icc.data(), icc.size(), img->frames[0].rgba.data(), std::size_t(w) * h);
                        img->info.icc = true;
                        break;
                    }
                }
            for (UINT i = 0; i < n; ++i)
                if (ctx[i])
                    ctx[i]->Release();
        }
    }
    return true;
}
} // namespace

std::string osVersions()
{
    return osCanDecode(Heic) ? "HEIC: Windows Imaging Component" : "HEIC: not here (" + gProbeWhy + ")";
}

// =====================================================================================================================
#elif defined(__APPLE__)

namespace
{
template <class T> struct CF
{
    T p = nullptr;
    ~CF()
    {
        if (p)
            CFRelease(p);
    }
};

double number(CFDictionaryRef d, CFStringRef key)
{
    if (!d)
        return 0;
    const void* v = CFDictionaryGetValue(d, key);
    double out = 0;
    if (v && CFGetTypeID(v) == CFNumberGetTypeID())
        CFNumberGetValue(static_cast<CFNumberRef>(v), kCFNumberDoubleType, &out);
    if (v && CFGetTypeID(v) == CFBooleanGetTypeID())
        out = CFBooleanGetValue(static_cast<CFBooleanRef>(v)) ? 1 : 0;
    return out;
}

double frameDelay(CGImageSourceRef src, size_t i)
{
    CF<CFDictionaryRef> props{CGImageSourceCopyPropertiesAtIndex(src, i, nullptr)};
    if (!props.p)
        return 0;
    const void* h = CFDictionaryGetValue(props.p, kCGImagePropertyHEICSDictionary);
    if (!h || CFGetTypeID(h) != CFDictionaryGetTypeID())
        return 0;
    double d = number(static_cast<CFDictionaryRef>(h), kCGImagePropertyHEICSUnclampedDelayTime);
    if (d <= 0)
        d = number(static_cast<CFDictionaryRef>(h), kCGImagePropertyHEICSDelayTime);
    return d * 1000.0;
}

bool run(Bytes b, int flags, Info& info, Image* img, Fail& fail)
{
    CF<CFDataRef> data{CFDataCreateWithBytesNoCopy(nullptr, b.p, static_cast<CFIndex>(b.n), kCFAllocatorNull)};
    if (!data.p)
        return fail.set(OutOfMemory, "not enough memory");
    CF<CGImageSourceRef> src{CGImageSourceCreateWithData(data.p, nullptr)};
    if (!src.p || CGImageSourceGetStatus(src.p) != kCGImageStatusComplete)
        return fail.set(Damaged, "ImageIO couldn't read the HEIC file");
    const size_t count = CGImageSourceGetCount(src.p);
    if (count == 0)
        return fail.set(Damaged, "the HEIC file has no picture");
    CF<CFDictionaryRef> props{CGImageSourceCopyPropertiesAtIndex(src.p, 0, nullptr)};
    info.format = Heic;
    info.width = static_cast<int>(number(props.p, kCGImagePropertyPixelWidth));
    info.height = static_cast<int>(number(props.p, kCGImagePropertyPixelHeight));
    info.alpha = number(props.p, kCGImagePropertyHasAlpha) != 0;
    info.bitDepth = static_cast<int>(number(props.p, kCGImagePropertyDepth));
    if (info.bitDepth <= 0)
        info.bitDepth = 8;
    info.icc = props.p && CFDictionaryGetValue(props.p, kCGImagePropertyProfileName) != nullptr;
    // an image sequence (.heics) has delays; a HEIC with several pictures (bursts, depth) shows the first
    const bool sequence = count > 1 && frameDelay(src.p, 0) > 0;
    info.frames = sequence ? static_cast<int>(count) : 1;
    info.animated = sequence;
    if (!img)
        return true;
    if (flags & FirstFrameOnly)
        info.frames = 1;
    if (!checkSize(info, fail))
        return false;
    img->info = info;
    if (!allocFrames(*img, info.frames, fail))
        return false;
    for (int i = 0; i < info.frames; ++i)
    {
        CF<CGImageRef> cg{CGImageSourceCreateImageAtIndex(src.p, static_cast<size_t>(i), nullptr)};
        if (!cg.p)
            return fail.set(Damaged, "ImageIO couldn't decode the HEIC picture");
        if (int(CGImageGetWidth(cg.p)) != info.width || int(CGImageGetHeight(cg.p)) != info.height)
            return fail.set(Damaged, "the pictures of the HEIC file differ in size");
        CGColorSpaceRef own = CGImageGetColorSpace(cg.p);
        CF<CGColorSpaceRef> srgb{CGColorSpaceCreateWithName(kCGColorSpaceSRGB)};
        CGColorSpaceRef space = (flags & KeepColours) && own && CGColorSpaceGetModel(own) == kCGColorSpaceModelRGB ? own : srgb.p;
        auto& px = img->frames[i].rgba;
        CF<CGContextRef> ctx{CGBitmapContextCreate(px.data(), info.width, info.height, 8, std::size_t(info.width) * 4, space,
                                                   kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big)};
        if (!ctx.p)
            return fail.set(OutOfMemory, "not enough memory");
        CGContextSetBlendMode(ctx.p, kCGBlendModeCopy);
        CGContextDrawImage(ctx.p, CGRectMake(0, 0, info.width, info.height), cg.p);
        img->frames[i].milliseconds = sequence ? frameDelay(src.p, static_cast<size_t>(i)) : 0;
    }
    // CoreGraphics only draws premultiplied
    if (flags & Premultiply)
        img->premultiplied = true;
    else
        for (auto& fr : img->frames)
            unpremultiply(fr.rgba.data(), fr.rgba.size() / 4);
    return true;
}
} // namespace

std::string osVersions() { return "HEIC: Apple ImageIO"; }

// =====================================================================================================================
#elif defined(__ANDROID__)

namespace
{
struct AImageDecoder;
struct AImageDecoderHeaderInfo;
struct Api
{
    int (*createFromBuffer)(const void*, size_t, AImageDecoder**) = nullptr;
    void (*del)(AImageDecoder*) = nullptr;
    const AImageDecoderHeaderInfo* (*header)(const AImageDecoder*) = nullptr;
    int32_t (*width)(const AImageDecoderHeaderInfo*) = nullptr;
    int32_t (*height)(const AImageDecoderHeaderInfo*) = nullptr;
    int (*alphaFlags)(const AImageDecoderHeaderInfo*) = nullptr;
    int (*setFormat)(AImageDecoder*, int32_t) = nullptr;
    int (*setUnpremul)(AImageDecoder*, bool) = nullptr;
    int (*setDataSpace)(AImageDecoder*, int32_t) = nullptr;
    size_t (*stride)(AImageDecoder*) = nullptr;
    int (*decodeImage)(AImageDecoder*, void*, size_t, size_t) = nullptr;
    bool ok = false;
};

const Api& api()
{
    static Api a = [] {
        Api r;
        void* lib = dlopen("libjnigraphics.so", RTLD_NOW);
        if (!lib)
            return r;
        auto sym = [&](auto& fn, const char* name) {
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(dlsym(lib, name));
            return fn != nullptr;
        };
        r.ok = sym(r.createFromBuffer, "AImageDecoder_createFromBuffer") && sym(r.del, "AImageDecoder_delete") &&
               sym(r.header, "AImageDecoder_getHeaderInfo") && sym(r.width, "AImageDecoderHeaderInfo_getWidth") &&
               sym(r.height, "AImageDecoderHeaderInfo_getHeight") && sym(r.alphaFlags, "AImageDecoderHeaderInfo_getAlphaFlags") &&
               sym(r.setFormat, "AImageDecoder_setAndroidBitmapFormat") && sym(r.setUnpremul, "AImageDecoder_setUnpremultipliedRequired") &&
               sym(r.setDataSpace, "AImageDecoder_setDataSpace") && sym(r.stride, "AImageDecoder_getMinimumStride") &&
               sym(r.decodeImage, "AImageDecoder_decodeImage");
        return r;
    }();
    return a;
}

bool run(Bytes b, int flags, Info& info, Image* img, Fail& fail)
{
    const Api& a = api();
    if (!a.ok)
        return fail.set(NotSupported, "HEIC needs Android 11 or newer");
    AImageDecoder* d = nullptr;
    if (a.createFromBuffer(b.p, b.n, &d) != 0 || !d)
        return fail.set(Damaged, "Android couldn't read the HEIC file");
    struct Del
    {
        const Api& a;
        AImageDecoder* d;
        ~Del() { a.del(d); }
    } del{a, d};
    const AImageDecoderHeaderInfo* h = a.header(d);
    info.format = Heic;
    info.width = a.width(h);
    info.height = a.height(h);
    info.alpha = a.alphaFlags(h) != 1; // ANDROID_BITMAP_FLAGS_ALPHA_OPAQUE
    info.frames = 1;
    if (!img)
        return true;
    if (!checkSize(info, fail))
        return false;
    img->info = info;
    if (!allocFrames(*img, 1, fail))
        return false;
    a.setFormat(d, 1);   // ANDROID_BITMAP_FORMAT_RGBA_8888
    a.setUnpremul(d, true);
    if (!(flags & KeepColours))
        a.setDataSpace(d, 142671872); // ADATASPACE_SRGB
    const size_t stride = a.stride(d);
    std::vector<std::uint8_t> tmp;
    std::uint8_t* dst = img->frames[0].rgba.data();
    if (stride != std::size_t(info.width) * 4)
    {
        tmp.resize(stride * info.height);
        dst = tmp.data();
    }
    if (a.decodeImage(d, dst, stride, stride * info.height) != 0)
        return fail.set(Damaged, "Android couldn't decode the HEIC picture");
    if (!tmp.empty())
        for (int y = 0; y < info.height; ++y)
            std::memcpy(img->frames[0].rgba.data() + std::size_t(y) * info.width * 4, tmp.data() + stride * y, std::size_t(info.width) * 4);
    return true;
}
} // namespace

std::string osVersions()
{
    return osCanDecode(Heic) ? "HEIC: Android AImageDecoder" : "HEIC: not here (" + gProbeWhy + ")";
}

// =====================================================================================================================
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)

namespace
{
struct heif_context;
struct heif_image_handle;
struct heif_image;
struct heif_error
{
    int code;
    int subcode;
    const char* message;
};
struct Api
{
    heif_context* (*alloc)() = nullptr;
    void (*free)(heif_context*) = nullptr;
    heif_error (*read)(heif_context*, const void*, size_t, const void*) = nullptr;
    heif_error (*primary)(heif_context*, heif_image_handle**) = nullptr;
    int (*width)(const heif_image_handle*) = nullptr;
    int (*height)(const heif_image_handle*) = nullptr;
    int (*hasAlpha)(const heif_image_handle*) = nullptr;
    void (*releaseHandle)(const heif_image_handle*) = nullptr;
    heif_error (*decode)(const heif_image_handle*, heif_image**, int, int, const void*) = nullptr;
    const uint8_t* (*plane)(const heif_image*, int, int*) = nullptr;
    void (*releaseImage)(const heif_image*) = nullptr;
    size_t (*iccSize)(const heif_image_handle*) = nullptr;
    heif_error (*icc)(const heif_image_handle*, void*) = nullptr;
    const char* (*version)() = nullptr;
    bool ok = false;
};

const Api& api()
{
    static Api a = [] {
        Api r;
        void* lib = dlopen("libheif.so.1", RTLD_NOW | RTLD_LOCAL);
        if (!lib)
            return r;
        auto sym = [&](auto& fn, const char* name) {
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(dlsym(lib, name));
            return fn != nullptr;
        };
        r.ok = sym(r.alloc, "heif_context_alloc") && sym(r.free, "heif_context_free") && sym(r.read, "heif_context_read_from_memory_without_copy") &&
               sym(r.primary, "heif_context_get_primary_image_handle") && sym(r.width, "heif_image_handle_get_width") &&
               sym(r.height, "heif_image_handle_get_height") && sym(r.hasAlpha, "heif_image_handle_has_alpha_channel") &&
               sym(r.releaseHandle, "heif_image_handle_release") && sym(r.decode, "heif_decode_image") &&
               sym(r.plane, "heif_image_get_plane_readonly") && sym(r.releaseImage, "heif_image_release") &&
               sym(r.iccSize, "heif_image_handle_get_raw_color_profile_size") && sym(r.icc, "heif_image_handle_get_raw_color_profile") &&
               sym(r.version, "heif_get_version");
        return r;
    }();
    return a;
}

bool run(Bytes b, int flags, Info& info, Image* img, Fail& fail)
{
    const Api& a = api();
    if (!a.ok)
        return fail.set(NotSupported, "HEIC needs the system's libheif (for example: sudo apt install libheif1 libheif-plugin-libde265)");
    heif_context* ctx = a.alloc();
    if (!ctx)
        return fail.set(OutOfMemory, "not enough memory");
    struct DelCtx
    {
        const Api& a;
        heif_context* c;
        ~DelCtx() { a.free(c); }
    } dc{a, ctx};
    heif_error e = a.read(ctx, b.p, b.n, nullptr);
    if (e.code != 0)
        return fail.set(Damaged, std::string("libheif: ") + (e.message ? e.message : "can't read the file"));
    heif_image_handle* h = nullptr;
    e = a.primary(ctx, &h);
    if (e.code != 0 || !h)
        return fail.set(Damaged, "the HEIC file has no picture");
    struct DelH
    {
        const Api& a;
        heif_image_handle* h;
        ~DelH() { a.releaseHandle(h); }
    } dh{a, h};
    info.format = Heic;
    info.width = a.width(h);
    info.height = a.height(h);
    info.alpha = a.hasAlpha(h) != 0;
    info.frames = 1;
    const size_t iccN = a.iccSize(h);
    info.icc = iccN > 0;
    if (!img)
        return true;
    if (!checkSize(info, fail))
        return false;
    img->info = info;
    if (!allocFrames(*img, 1, fail))
        return false;
    heif_image* im = nullptr;
    e = a.decode(h, &im, 1 /* heif_colorspace_RGB */, 11 /* heif_chroma_interleaved_RGBA */, nullptr);
    if (e.code != 0 || !im)
        return fail.set(NotSupported, std::string("libheif couldn't decode the picture (is libheif-plugin-libde265 installed?) ") + (e.message ? e.message : ""));
    struct DelI
    {
        const Api& a;
        heif_image* i;
        ~DelI() { a.releaseImage(i); }
    } di{a, im};
    int stride = 0;
    const uint8_t* p = a.plane(im, 10 /* heif_channel_interleaved */, &stride);
    if (!p || stride < info.width * 4)
        return fail.set(Damaged, "libheif gave no pixels");
    for (int y = 0; y < info.height; ++y)
        std::memcpy(img->frames[0].rgba.data() + std::size_t(y) * info.width * 4, p + std::size_t(y) * stride, std::size_t(info.width) * 4);
    if (iccN && !(flags & KeepColours))
    {
        std::vector<std::uint8_t> icc(iccN);
        if (a.icc(h, icc.data()).code == 0 && !iccIsSrgb(icc.data(), icc.size()))
            iccToSrgb(icc.data(), icc.size(), img->frames[0].rgba.data(), std::size_t(info.width) * info.height);
    }
    return true;
}
} // namespace

std::string osVersions()
{
    const Api& a = api();
    return a.ok ? std::string("HEIC: system libheif ") + a.version() : std::string("HEIC: needs the system's libheif");
}

// =====================================================================================================================
#else

namespace
{
// GMImageFormats_native.cpp gives HEIC files to the browser in the _async functions
bool run(Bytes, int, Info&, Image*, Fail& fail)
{
    return gmif_js_heic() ? fail.set(AsyncOnly, "this browser reads HEIC: use the _async functions")
                          : fail.set(NotSupported, "this browser can't read HEIC (Safari can)");
}
} // namespace
std::string osVersions() { return "HEIC: the browser's own (Safari)"; }

#endif

namespace
{
bool probe()
{
    Image img;
    Fail fail;
    Info info;
    const bool ok = run(Bytes{kHeicProbe, sizeof kHeicProbe}, 0, info, &img, fail) && img.frames.size() == 1 && info.width == kHeicProbeWidth;
    if (!ok)
        gProbeWhy = fail.message.empty() ? std::string("the test picture came out wrong") : fail.message;
    return ok;
}
} // namespace

const std::uint8_t* heicProbe() { return kHeicProbe; }
std::size_t heicProbeSize() { return sizeof kHeicProbe; }

bool infoOs(Bytes b, Format f, Info& out, Fail& fail)
{
    (void)f;
    return run(b, 0, out, nullptr, fail);
}

bool decodeOs(Bytes b, Format f, int flags, Image& out, Fail& fail)
{
    (void)f;
    return run(b, flags, out.info, &out, fail);
}

} // namespace gmif::detail
