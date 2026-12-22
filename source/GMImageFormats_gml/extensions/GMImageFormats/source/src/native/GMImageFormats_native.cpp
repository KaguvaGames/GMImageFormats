// GMImageFormats extension: the GML functions (declarations generated from spec.gmidl in code_gen/native). The work is in src/core.
#include "GMImageFormats_native.h"

#include "imageformats.h"

#include <atomic>
#include <cctype>
#include <cstdio>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <thread>

using gm::wire::GMBuffer;
using gm::wire::GMFunction;
using namespace gmif;

#define GMIMAGEFORMATS_VERSION "1.0.0"

#if defined(__EMSCRIPTEN__)
// tools/web/bridge.js. The game's buffers are copied into WebAssembly's memory only when the C++ says it reads them, and
// back when it wrote them.
extern "C" void gmif_reading(const void* p, std::uint32_t bytes);
extern "C" void gmif_written(const void* p, std::uint32_t bytes);
extern "C" void gmif_js_fetch(const char* path, double handle);                        // -> gmif_web_fetched
extern "C" void gmif_js_decode(const std::uint8_t* p, std::uint32_t n, double handle); // -> gmif_web_decoded
extern "C" int gmif_js_heic();
#else
inline void gmif_reading(const void*, std::uint32_t) {}
inline void gmif_written(const void*, std::uint32_t) {}
#endif

namespace
{

// ----- the worker threads ----------------------------------------------------------------------------------------------
// Two threads take the async work in turn. In a browser (no threads) the work runs at once; the callback still comes
// on the next step, as everywhere.
class Pool
{
public:
    bool post(std::function<void()> f)
    {
#if defined(__EMSCRIPTEN__)
        f();
        return true;
#else
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_)
            return false;
        try
        {
            while (threads_.size() < 2)
                threads_.emplace_back([this] { loop(); });
        }
        catch (...)
        {
            if (threads_.empty())
                return false;
        }
        work_.push_back(std::move(f));
        cv_.notify_one();
        return true;
#endif
    }
    void quit()
    {
#if !defined(__EMSCRIPTEN__)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
            work_.clear();
            cv_.notify_all();
        }
        for (auto& t : threads_)
            if (t.joinable())
                t.join();
        threads_.clear();
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = false;
#endif
    }

private:
#if !defined(__EMSCRIPTEN__)
    void loop()
    {
        for (;;)
        {
            std::function<void()> f;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                cv_.wait(lock, [this] { return stopping_ || !work_.empty(); });
                if (stopping_)
                    return;
                f = std::move(work_.front());
                work_.pop_front();
            }
            f();
        }
    }
    std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<std::function<void()>> work_;
    std::vector<std::thread> threads_;
    bool stopping_ = false;
#endif
};
Pool gPool;

// ----- handles -------------------------------------------------------------------------------------------------------
// The result of a job: written by the worker, read by the game after `done`
struct Result
{
    std::atomic<bool> done{false};
    Fail fail;
    Image image;
    std::vector<std::uint8_t> bytes;
};

struct Slot
{
    enum Kind
    {
        Picture,
        Encoded,
        Anim
    } kind = Picture;
    std::shared_ptr<Result> result;
    std::unique_ptr<AnimEncoder> anim;
};

// Only the game's thread touches these
std::map<double, Slot> gSlots;
double gNext = 1;
int gErrorCode = Ok;
std::string gError;
std::shared_ptr<std::atomic<bool>> gAlive = std::make_shared<std::atomic<bool>>(true);

double bad(int code, std::string message)
{
    gErrorCode = code;
    gError = std::move(message);
    return code;
}
double bad(const Fail& f) { return f.code == Ok ? bad(Internal, "failed") : bad(f.code, f.message); }
double good(double v = Ok)
{
    gErrorCode = Ok;
    gError.clear();
    return v;
}

double add(Slot s)
{
    const double h = gNext++;
    gSlots.emplace(h, std::move(s));
    return h;
}

Slot* slotOf(double h, Slot::Kind kind)
{
    const auto it = gSlots.find(h);
    if (it == gSlots.end() || it->second.kind != kind)
    {
        bad(InvalidHandle, kind == Slot::Picture ? "no such picture" : kind == Slot::Encoded ? "no such encoded file" : "no such animation");
        return nullptr;
    }
    if (it->second.result && !it->second.result->done)
    {
        bad(InvalidHandle, "still being made: wait for the callback");
        return nullptr;
    }
    if (it->second.result && it->second.result->fail.code != Ok)
    {
        bad(it->second.result->fail);
        return nullptr;
    }
    return &it->second;
}

bool rangeOf(const GMBuffer& b, double offset, double size, Bytes& r)
{
    const auto total = static_cast<double>(b.length());
    if (!b.data() || !(offset >= 0) || offset > total || std::isnan(size))
        return bad(InvalidArgument, "the offset is outside the buffer") == Ok;
    const double n = size < 0 ? total - offset : size;
    if (n > total - offset)
        return bad(InvalidArgument, "the buffer ends too early: it has " + std::to_string(static_cast<std::uint64_t>(b.length())) + " bytes") == Ok;
    r.p = static_cast<const std::uint8_t*>(b.data()) + static_cast<std::size_t>(offset);
    r.n = static_cast<std::size_t>(n);
    gmif_reading(r.p, static_cast<std::uint32_t>(r.n));
    return true;
}

int flagsOf(double f) { return f >= 0 && f < 256 ? static_cast<int>(f) : 0; }

bool pixelsOf(const GMBuffer& b, double offset, double w, double h, const std::uint8_t*& p)
{
    if (!(w >= 1 && h >= 1 && w <= 1e6 && h <= 1e6) || w != std::floor(w) || h != std::floor(h))
        return bad(InvalidArgument, "width and height must be whole numbers above 0") == Ok;
    Bytes r;
    if (!rangeOf(b, offset, w * h * 4, r))
        return false;
    p = r.p;
    return true;
}

EncodeOptions optionsOf(double format, double quality, bool lossless, double effort, double flags)
{
    EncodeOptions o;
    o.format = std::isnan(format) ? 0 : static_cast<int>(format);
    o.quality = std::isnan(quality) ? 90 : static_cast<int>(std::lround(quality));
    o.lossless = lossless;
    o.effort = std::isnan(effort) ? 4 : static_cast<int>(std::lround(effort < 0 ? 0 : effort > 9 ? 9 : effort));
    o.premultiplied = (flagsOf(flags) & Premultiply) != 0;
    return o;
}

// Delivers the end of a job: the callback, exactly once, unless the extension was shut down meanwhile
void deliver(const std::shared_ptr<std::atomic<bool>>& alive, const GMFunction& callback, double handle, const Fail& fail)
{
    if (*alive)
        callback.call(handle, static_cast<double>(fail.code), fail.message);
}

} // namespace

// =====================================================================================================================
// General
// =====================================================================================================================

std::string image_format_get_version() { return GMIMAGEFORMATS_VERSION; }

std::string image_format_library_versions() { return libraryVersions(); }

std::int32_t image_format_last_error_code() { return gErrorCode; }

std::string image_format_last_error() { return gError; }

bool image_format_can_decode(double format) { return !std::isnan(format) && canDecode(static_cast<int>(format)); }

bool image_format_can_encode(double format) { return !std::isnan(format) && canEncode(static_cast<int>(format)); }

std::int32_t image_format_detect(GMBuffer buffer, double offset, double bytes)
{
    Bytes r;
    if (!rangeOf(buffer, offset, bytes, r))
        return Unknown;
    good();
    return detect(r);
}

std::string image_format_name(double format) { return formatName(std::isnan(format) ? 0 : static_cast<int>(format)); }

std::int32_t image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes)
{
    const double v[5] = {max_width, max_height, max_pixels, max_frames, max_megabytes};
    for (double x : v)
        if (std::isnan(x) || x < 0)
            return static_cast<std::int32_t>(bad(InvalidArgument, "limits can't be below 0"));
    const Limits d;
    Limits l;
    l.maxWidth = max_width > 0 ? max_width : d.maxWidth;
    l.maxHeight = max_height > 0 ? max_height : d.maxHeight;
    l.maxPixels = max_pixels > 0 ? max_pixels : d.maxPixels;
    l.maxFrames = max_frames > 0 ? max_frames : d.maxFrames;
    l.maxBytes = max_megabytes > 0 ? max_megabytes * 1024 * 1024 : d.maxBytes;
    setLimits(l);
    return static_cast<std::int32_t>(good());
}

bool image_format_is_ready() { return true; }

std::int32_t image_format_get_count() { return static_cast<std::int32_t>(gSlots.size()); }

void image_format_shutdown()
{
    *gAlive = false; // no callback after this
    gPool.quit();
    gSlots.clear();
    gAlive = std::make_shared<std::atomic<bool>>(true);
}

// =====================================================================================================================
// Reading
// =====================================================================================================================

std::vector<double> __image_format_info(GMBuffer buffer, double offset, double bytes)
{
    Bytes r;
    if (!rangeOf(buffer, offset, bytes, r))
        return {};
    Info i;
    Fail fail;
    if (!info(r, i, fail))
    {
        bad(fail);
        return {};
    }
    good();
    return {double(i.format), double(i.width), double(i.height), double(i.frames), i.alpha ? 1.0 : 0.0, i.animated ? 1.0 : 0.0,
            double(i.loops),  double(i.bitDepth), i.icc ? 1.0 : 0.0, i.hdr ? 1.0 : 0.0};
}

double __image_format_decode(GMBuffer buffer, double offset, double bytes, double flags)
{
    Bytes r;
    if (!rangeOf(buffer, offset, bytes, r))
        return gErrorCode;
    auto res = std::make_shared<Result>();
    if (!decode(r, flagsOf(flags), res->image, res->fail))
        return bad(res->fail);
    res->done = true;
    Slot s;
    s.result = std::move(res);
    return good(add(std::move(s)));
}

#if defined(__EMSCRIPTEN__)
namespace
{
// Work that the browser does (fetching a file, decoding HEIC): its callback waits here
struct Pending
{
    std::shared_ptr<Result> result;
    int flags;
    GMFunction callback;
    std::shared_ptr<std::atomic<bool>> alive;
};
std::map<double, Pending> gPending;

void finishPending(double h)
{
    const auto it = gPending.find(h);
    if (it == gPending.end())
        return;
    Pending p = it->second;
    gPending.erase(it);
    p.result->done = true;
    deliver(p.alive, p.callback, h, p.result->fail);
}

// Decodes bytes for a pending handle: at once, or HEIC by the browser
void decodePending(double h, const std::uint8_t* data, std::size_t n)
{
    Pending& p = gPending.at(h);
    if (detect(Bytes{data, n}) == Heic && gmif_js_heic())
    {
        gmif_js_decode(data, static_cast<std::uint32_t>(n), h); // the browser copies the bytes at once
        return;
    }
    decode(Bytes{data, n}, p.flags, p.result->image, p.result->fail);
    finishPending(h);
}
} // namespace
#endif

double __image_format_decode_async(GMBuffer buffer, double offset, double bytes, double flags, const GMFunction& callback)
{
#if defined(__EMSCRIPTEN__)
    {
        Bytes r;
        if (!rangeOf(buffer, offset, bytes, r))
            return gErrorCode;
        auto res = std::make_shared<Result>();
        Slot s;
        s.result = res;
        const double h = add(std::move(s));
        gPending[h] = Pending{res, flagsOf(flags), callback, gAlive};
        decodePending(h, r.p, r.n);
        return good(h);
    }
#endif

    Bytes r;
    if (!rangeOf(buffer, offset, bytes, r))
        return gErrorCode;
    auto copy = std::make_shared<std::vector<std::uint8_t>>();
    try
    {
        copy->assign(r.p, r.p + r.n);
    }
    catch (const std::bad_alloc&)
    {
        return bad(OutOfMemory, "not enough memory for a copy of the file");
    }
    auto res = std::make_shared<Result>();
    Slot s;
    s.result = res;
    const double h = add(std::move(s));
    const int f = flagsOf(flags);
    auto alive = gAlive;
    if (!gPool.post([copy, res, f, h, callback, alive] {
            decode(Bytes{copy->data(), copy->size()}, f, res->image, res->fail);
            res->done = true;
            deliver(alive, callback, h, res->fail);
        }))
    {
        gSlots.erase(h);
        return bad(OutOfMemory, "no thread could be started");
    }
    return good(h);
}

namespace
{
// A whole file. Linux and real iPhones ship Included Files in lower case: the name is tried that way too.
bool readFile(std::string path, std::vector<std::uint8_t>& out, Fail& fail)
{
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        std::FILE* f = std::fopen(path.c_str(), "rb");
        if (f)
        {
            std::fseek(f, 0, SEEK_END);
            const long n = std::ftell(f);
            std::fseek(f, 0, SEEK_SET);
            if (n < 0 || double(n) > 2147483647.0)
            {
                std::fclose(f);
                return fail.set(TooBig, "the file is over 2 GB");
            }
            try
            {
                out.resize(static_cast<std::size_t>(n));
            }
            catch (const std::bad_alloc&)
            {
                std::fclose(f);
                return fail.set(OutOfMemory, "not enough memory for the file");
            }
            const std::size_t got = n ? std::fread(out.data(), 1, out.size(), f) : 0;
            std::fclose(f);
            return got == out.size() || fail.set(FileNotFound, "the file couldn't be read: " + path);
        }
        const auto slash = path.find_last_of("/\\");
        std::string lower = path;
        for (std::size_t i = slash == std::string::npos ? 0 : slash + 1; i < lower.size(); ++i)
            lower[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(lower[i])));
        if (lower == path)
            break;
        path = lower;
    }
    return fail.set(FileNotFound, "no such file: " + path);
}
} // namespace

double __image_format_decode_file_async(std::string_view path, double flags, const GMFunction& callback)
{
    if (path.empty())
        return bad(InvalidArgument, "no file name");
#if defined(__EMSCRIPTEN__)
    {
        auto res = std::make_shared<Result>();
        Slot s;
        s.result = res;
        const double h = add(std::move(s));
        gPending[h] = Pending{res, flagsOf(flags), callback, gAlive};
        gmif_js_fetch(std::string(path).c_str(), h);
        return good(h);
    }
#endif
    auto res = std::make_shared<Result>();
    Slot s;
    s.result = res;
    const double h = add(std::move(s));
    const int f = flagsOf(flags);
    auto alive = gAlive;
    std::string p(path);
    if (!gPool.post([p, res, f, h, callback, alive] {
            std::vector<std::uint8_t> bytes;
            if (readFile(p, bytes, res->fail))
                decode(Bytes{bytes.data(), bytes.size()}, f, res->image, res->fail);
            res->done = true;
            deliver(alive, callback, h, res->fail);
        }))
    {
        gSlots.erase(h);
        return bad(OutOfMemory, "no thread could be started");
    }
    return good(h);
}

std::vector<double> __image_format_image_info(double handle)
{
    Slot* s = slotOf(handle, Slot::Picture);
    if (!s)
        return {};
    const Image& im = s->result->image;
    good();
    return {double(im.info.width), double(im.info.height), double(im.frames.size()), im.info.alpha ? 1.0 : 0.0, double(im.info.format),
            double(im.info.loops), im.premultiplied ? 1.0 : 0.0, double(im.info.width) * im.info.height * 4};
}

std::vector<double> __image_format_image_durations(double handle)
{
    Slot* s = slotOf(handle, Slot::Picture);
    if (!s)
        return {};
    std::vector<double> out;
    for (const auto& f : s->result->image.frames)
        out.push_back(f.milliseconds);
    good();
    return out;
}

std::int32_t __image_format_frame_read(double handle, double frame, GMBuffer destination, double offset)
{
    Slot* s = slotOf(handle, Slot::Picture);
    if (!s)
        return gErrorCode;
    const Image& im = s->result->image;
    if (!(frame >= 0 && frame < double(im.frames.size())) || frame != std::floor(frame))
        return static_cast<std::int32_t>(bad(InvalidArgument, "no such frame: the picture has " + std::to_string(im.frames.size())));
    const auto& px = im.frames[static_cast<std::size_t>(frame)].rgba;
    if (!destination.data() || !(offset >= 0) || double(destination.length()) - offset < double(px.size()))
        return static_cast<std::int32_t>(bad(InvalidArgument, "the buffer is too small: the frame needs " + std::to_string(px.size()) + " bytes from the offset"));
    std::memcpy(static_cast<std::uint8_t*>(destination.data()) + static_cast<std::size_t>(offset), px.data(), px.size());
    gmif_written(static_cast<std::uint8_t*>(destination.data()) + static_cast<std::size_t>(offset), static_cast<std::uint32_t>(px.size()));
    return static_cast<std::int32_t>(good());
}

// =====================================================================================================================
// Writing
// =====================================================================================================================

double __image_format_encode(GMBuffer buffer, double offset, double width, double height, double format, double quality, bool lossless,
                             double effort, double flags)
{
    const std::uint8_t* p = nullptr;
    if (!pixelsOf(buffer, offset, width, height, p))
        return gErrorCode;
    auto res = std::make_shared<Result>();
    if (!encode(p, static_cast<int>(width), static_cast<int>(height), optionsOf(format, quality, lossless, effort, flags), res->bytes, res->fail))
        return bad(res->fail);
    res->done = true;
    Slot s;
    s.kind = Slot::Encoded;
    s.result = std::move(res);
    return good(add(std::move(s)));
}

double __image_format_encode_async(GMBuffer buffer, double offset, double width, double height, double format, double quality, bool lossless,
                                   double effort, double flags, const GMFunction& callback)
{
    const std::uint8_t* p = nullptr;
    if (!pixelsOf(buffer, offset, width, height, p))
        return gErrorCode;
    const EncodeOptions o = optionsOf(format, quality, lossless, effort, flags);
    if (!canEncode(o.format))
        return bad(NotSupported, std::string("this extension can't write ") + formatName(o.format) + " files");
    auto copy = std::make_shared<std::vector<std::uint8_t>>();
    try
    {
        copy->assign(p, p + static_cast<std::size_t>(width * height * 4));
    }
    catch (const std::bad_alloc&)
    {
        return bad(OutOfMemory, "not enough memory for a copy of the pixels");
    }
    auto res = std::make_shared<Result>();
    Slot s;
    s.kind = Slot::Encoded;
    s.result = res;
    const double h = add(std::move(s));
    const int w = static_cast<int>(width), ht = static_cast<int>(height);
    auto alive = gAlive;
    if (!gPool.post([copy, res, w, ht, o, h, callback, alive] {
            encode(copy->data(), w, ht, o, res->bytes, res->fail);
            res->done = true;
            deliver(alive, callback, h, res->fail);
        }))
    {
        gSlots.erase(h);
        return bad(OutOfMemory, "no thread could be started");
    }
    return good(h);
}

double __image_format_anim_begin(double width, double height, double loop_count, double quality, bool lossless, double effort)
{
    if (!(width >= 1 && height >= 1 && width <= 16383 && height <= 16383) || width != std::floor(width) || height != std::floor(height))
        return bad(InvalidArgument, "width and height must be whole numbers from 1 to 16383");
    Fail fail;
    EncodeOptions o = optionsOf(WebP, quality, lossless, effort, 0);
    auto a = AnimEncoder::make(static_cast<int>(width), static_cast<int>(height), std::isnan(loop_count) ? 0 : static_cast<int>(loop_count),
                               o.quality, lossless, o.effort, fail);
    if (!a)
        return bad(fail);
    Slot s;
    s.kind = Slot::Anim;
    s.anim = std::move(a);
    return good(add(std::move(s)));
}

std::int32_t __image_format_anim_add(double anim, GMBuffer buffer, double offset, double milliseconds, double flags)
{
    Slot* s = slotOf(anim, Slot::Anim);
    if (!s)
        return gErrorCode;
    const std::uint8_t* p = nullptr;
    if (!pixelsOf(buffer, offset, s->anim->width, s->anim->height, p))
        return gErrorCode;
    Fail fail;
    if (!s->anim->add(p, std::isnan(milliseconds) ? 100 : milliseconds, (flagsOf(flags) & Premultiply) != 0, fail))
        return static_cast<std::int32_t>(bad(fail));
    return static_cast<std::int32_t>(good());
}

double __image_format_anim_end(double anim)
{
    Slot* s = slotOf(anim, Slot::Anim);
    if (!s)
        return gErrorCode;
    auto res = std::make_shared<Result>();
    Fail fail;
    if (!s->anim->finish(res->bytes, fail))
        return bad(fail);
    res->done = true;
    gSlots.erase(anim);
    Slot e;
    e.kind = Slot::Encoded;
    e.result = std::move(res);
    return good(add(std::move(e)));
}

double __image_format_encoded_size(double handle)
{
    Slot* s = slotOf(handle, Slot::Encoded);
    if (!s)
        return gErrorCode;
    return good(static_cast<double>(s->result->bytes.size()));
}

std::int32_t __image_format_encoded_read(double handle, GMBuffer destination, double offset)
{
    Slot* s = slotOf(handle, Slot::Encoded);
    if (!s)
        return gErrorCode;
    const auto& b = s->result->bytes;
    if (!destination.data() || !(offset >= 0) || double(destination.length()) - offset < double(b.size()))
        return static_cast<std::int32_t>(bad(InvalidArgument, "the buffer is too small: the file has " + std::to_string(b.size()) + " bytes"));
    std::memcpy(static_cast<std::uint8_t*>(destination.data()) + static_cast<std::size_t>(offset), b.data(), b.size());
    gmif_written(static_cast<std::uint8_t*>(destination.data()) + static_cast<std::size_t>(offset), static_cast<std::uint32_t>(b.size()));
    return static_cast<std::int32_t>(good());
}

std::int32_t __image_format_free(double handle)
{
    // a job still running keeps its own share of the result: freeing it now is fine, its callback still comes
    if (gSlots.erase(handle) == 0)
        return static_cast<std::int32_t>(bad(InvalidHandle, "no such picture or file"));
    return static_cast<std::int32_t>(good());
}

std::int32_t __image_format_error(double code, std::string_view text)
{
    bad(static_cast<int>(code), std::string(text));
    return static_cast<std::int32_t>(code);
}

#if defined(__EMSCRIPTEN__)
// ---------------------------------------------------------------------------------------------------------------------
// HTML5: what tools/web/bridge.js calls when the browser has done its part
extern "C" {
// A file fetched for __image_format_decode_file_async: its bytes (freed by the caller), or ok = 0 when it wasn't there
__attribute__((used, visibility("default"))) void gmif_web_fetched(double handle, const std::uint8_t* data, std::uint32_t n, int ok)
{
    const auto it = gPending.find(handle);
    if (it == gPending.end())
        return;
    if (!ok)
    {
        it->second.result->fail.set(FileNotFound, "the file couldn't be fetched");
        finishPending(handle);
        return;
    }
    decodePending(handle, data, n);
}
// A HEIC picture the browser decoded: straight RGBA, or rgba = 0 when it couldn't
__attribute__((used, visibility("default"))) void gmif_web_decoded(double handle, int width, int height, const std::uint8_t* rgba)
{
    const auto it = gPending.find(handle);
    if (it == gPending.end())
        return;
    Result& r = *it->second.result;
    if (!rgba || width <= 0 || height <= 0)
    {
        r.fail.set(Damaged, "the browser couldn't decode the HEIC picture");
        finishPending(handle);
        return;
    }
    r.image.info.format = Heic;
    r.image.info.width = width;
    r.image.info.height = height;
    r.image.info.frames = 1;
    r.image.info.bitDepth = 8;
    bool alpha = false;
    for (std::size_t i = 3; i < std::size_t(width) * height * 4 && !alpha; i += 4)
        alpha = rgba[i] != 255;
    r.image.info.alpha = alpha;
    if (gmif::detail::checkSize(r.image.info, r.fail) && gmif::detail::allocFrames(r.image, 1, r.fail))
    {
        std::memcpy(r.image.frames[0].rgba.data(), rgba, std::size_t(width) * height * 4);
        if (it->second.flags & Premultiply)
        {
            gmif::detail::premultiply(r.image.frames[0].rgba.data(), std::size_t(width) * height);
            r.image.premultiplied = true;
        }
    }
    finishPending(handle);
}
// The small HEIC file that shows whether this browser decodes HEIC
__attribute__((used, visibility("default"))) const std::uint8_t* gmif_web_probe(std::uint32_t* size)
{
    *size = static_cast<std::uint32_t>(gmif::detail::heicProbeSize());
    return gmif::detail::heicProbe();
}
}
#endif
