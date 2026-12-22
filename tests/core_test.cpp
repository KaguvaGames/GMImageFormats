// Tests of the core alone: every reference file against its manifest, the encoders, damaged files, limits.
// Usage: core_test <folder of gmif_tests> [folder for pictures]. Last line: RESULT=PASS or RESULT=FAIL.
#include "imageformats.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace gmif;

static int gPass = 0, gFail = 0;
#define CHECK(c, ...)                                                                                                                      \
    do                                                                                                                                     \
    {                                                                                                                                      \
        if (c)                                                                                                                             \
            ++gPass;                                                                                                                       \
        else                                                                                                                               \
        {                                                                                                                                  \
            ++gFail;                                                                                                                       \
            std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c);                                                                        \
            std::printf(__VA_ARGS__);                                                                                                      \
            std::printf("\n");                                                                                                             \
        }                                                                                                                                  \
    } while (0)

static std::vector<std::uint8_t> readFile(const std::string& p)
{
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

static std::uint32_t crc32(const std::uint8_t* p, std::size_t n)
{
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i)
    {
        c ^= p[i];
        for (int k = 0; k < 8; ++k)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

struct Diff
{
    int max = 0;
    double mean = 0;
};
static Diff diff(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b, bool clear)
{
    Diff d;
    if (a.size() != b.size())
        return {999, 999};
    double sum = 0;
    std::size_t n = 0;
    for (std::size_t i = 0; i < a.size(); i += 4)
    {
        const bool bothClear = a[i + 3] == 0 && b[i + 3] == 0;
        for (int c = 0; c < 4; ++c)
        {
            if (clear && bothClear && c < 3)
                continue;
            const int v = std::abs(int(a[i + c]) - int(b[i + c]));
            d.max = v > d.max ? v : d.max;
            sum += v;
            ++n;
        }
    }
    d.mean = n ? sum / double(n) : 0;
    return d;
}

static std::vector<std::string> split(const std::string& s, char c)
{
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string x;
    while (std::getline(ss, x, c))
        out.push_back(x);
    return out;
}

static double ms(std::chrono::steady_clock::time_point t)
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    std::ifstream mf(dir + "/manifest.txt");
    CHECK(mf.good(), "no manifest in %s", dir.c_str());
    std::vector<std::vector<std::string>> tests;
    std::map<std::string, std::uint32_t> crcs;
    for (std::string line; std::getline(mf, line);)
    {
        auto f = split(line, ' ');
        if (f.size() == 3 && f[0] == "crc")
            crcs[f[1]] = static_cast<std::uint32_t>(std::stoul(f[2]));
        else if (f.size() == 17)
            tests.push_back(f);
    }
    std::printf("%s\n", libraryVersions().c_str());
    std::printf("HEIC here: %s\n", canDecode(Heic) ? "yes" : "no");

    // expected pictures: our PNG reader must give exactly the pixels the manifest's CRC says
    std::map<std::string, std::vector<std::uint8_t>> expected;
    for (auto& [name, crc] : crcs)
    {
        auto bytes = readFile(dir + "/" + name);
        Image im;
        Fail fail;
        const bool ok = decode(Bytes{bytes.data(), bytes.size()}, KeepColours, im, fail);
        CHECK(ok, "%s: %s", name.c_str(), fail.message.c_str());
        if (ok)
        {
            const auto c = crc32(im.frames[0].rgba.data(), im.frames[0].rgba.size());
            CHECK(c == crc, "%s crc %08x, expected %08x", name.c_str(), c, crc);
            expected[name] = im.frames[0].rgba;
        }
    }

    for (auto& t : tests)
    {
        const std::string file = t[0];
        const int format = std::stoi(t[1]), w = std::stoi(t[2]), h = std::stoi(t[3]), frames = std::stoi(t[4]);
        const int alpha = std::stoi(t[5]), animated = std::stoi(t[6]), loops = std::stoi(t[7]), icc = std::stoi(t[8]), hdr = std::stoi(t[9]);
        const int maxd = std::stoi(t[11]);
        const double meand = std::stod(t[12]);
        const bool clear = t[13] == "1";
        auto bytes = readFile(dir + "/" + file);
        const Bytes b{bytes.data(), bytes.size()};
        CHECK(detect(b) == format, "%s detected as %d", file.c_str(), int(detect(b)));
        if (format == Heic && !canDecode(Heic))
        {
            // try it anyway, for the message: it shows whether the probe or the decoder is the problem
            Image im;
            Fail f;
            const bool ok = gmif::detail::decodeOs(b, Heic, 0, im, f);
            std::printf("skip %s: no HEIC on this system (a direct try: %s)\n", file.c_str(), ok ? "it decodes!" : f.message.c_str());
            continue;
        }
        Info i;
        Fail fail;
        CHECK(info(b, i, fail), "%s info: %s", file.c_str(), fail.message.c_str());
        CHECK(i.width == w && i.height == h, "%s size %dx%d", file.c_str(), i.width, i.height);
        CHECK(i.frames == frames, "%s frames %d", file.c_str(), i.frames);
        CHECK(int(i.alpha) == alpha, "%s alpha %d", file.c_str(), int(i.alpha));
        CHECK(int(i.animated) == animated, "%s animated %d", file.c_str(), int(i.animated));
        CHECK(i.loops == loops, "%s loops %d", file.c_str(), i.loops);
        if (format != Heic)
            CHECK(int(i.icc) == icc, "%s icc %d", file.c_str(), int(i.icc));
        CHECK(int(i.hdr) == hdr, "%s hdr %d", file.c_str(), int(i.hdr));

        Image im;
        const auto t0 = std::chrono::steady_clock::now();
        const bool ok = decode(b, 0, im, fail);
        const double took = ms(t0);
        CHECK(ok, "%s decode: %s", file.c_str(), fail.message.c_str());
        if (!ok)
            continue;
        CHECK(int(im.frames.size()) == frames, "%s decoded frames %zu", file.c_str(), im.frames.size());
        const auto exp = t[15] == "-" ? std::vector<std::string>{} : split(t[15], ',');
        const auto durs = t[16] == "-" ? std::vector<std::string>{} : split(t[16], ',');
        Diff worst;
        for (std::size_t f = 0; f < im.frames.size() && f < exp.size(); ++f)
        {
            const Diff d = diff(im.frames[f].rgba, expected[exp[f]], clear);
            worst.max = d.max > worst.max ? d.max : worst.max;
            worst.mean = d.mean > worst.mean ? d.mean : worst.mean;
        }
        if (!exp.empty())
            CHECK(worst.max <= maxd && worst.mean <= meand + 1e-9, "%s differs: max %d (allowed %d), mean %.3f (allowed %.3f)", file.c_str(),
                  worst.max, maxd, worst.mean, meand);
        for (std::size_t f = 0; f < durs.size() && f < im.frames.size(); ++f)
            CHECK(std::fabs(im.frames[f].milliseconds - std::stod(durs[f])) < 0.5, "%s frame %zu lasts %.1f ms", file.c_str(), f,
                  im.frames[f].milliseconds);
        std::printf("ok %-22s %-7s %4dx%-4d %d frame(s)  max %2d mean %.3f  %.1f ms\n", file.c_str(), formatName(format), w, h, frames, worst.max,
                    worst.mean, took);

        if (t[14] == "0")
        {
            // HDR / tagged: the conversion must change the pixels, KeepColours must not
            Image keep;
            CHECK(decode(b, KeepColours, keep, fail), "%s keep: %s", file.c_str(), fail.message.c_str());
            if (!keep.frames.empty())
                CHECK(diff(keep.frames[0].rgba, im.frames[0].rgba, false).max > 0, "%s: the colour conversion changed nothing", file.c_str());
        }

        // first frame only, premultiplied
        Image first;
        CHECK(decode(b, FirstFrameOnly | Premultiply, first, fail) && first.frames.size() == 1 && first.premultiplied, "%s first: %s", file.c_str(),
              fail.message.c_str());
        if (!first.frames.empty())
        {
            auto pm = im.frames[0].rgba;
            detail::premultiply(pm.data(), pm.size() / 4);
            CHECK(diff(first.frames[0].rgba, pm, false).max == 0, "%s premultiplied differs", file.c_str());
        }

        // damaged: cut short at several places, and bytes changed: must fail or succeed, never crash
        for (int cut : {1, 8, 16, 40, 100, int(bytes.size() / 3), int(bytes.size() / 2), int(bytes.size()) - 1})
        {
            if (cut <= 0 || cut >= int(bytes.size()))
                continue;
            Image d;
            Fail f2;
            const bool r = decode(Bytes{bytes.data(), std::size_t(cut)}, 0, d, f2);
            CHECK(r || f2.code != Ok, "%s cut at %d: failed without a code", file.c_str(), cut);
        }
    }

    // ---- limits ----
    {
        auto bytes = readFile(dir + "/photo_lossy.webp");
        Limits l;
        l.maxWidth = 100;
        setLimits(l);
        Image im;
        Fail fail;
        CHECK(!decode(Bytes{bytes.data(), bytes.size()}, 0, im, fail) && fail.code == TooBig, "limit width: %d", fail.code);
        setLimits(Limits{});
        for (const char* f : {"photo_lossy.avif", "photo_lossy.jxl", "photo.qoi", "photo.bmp"})
        {
            auto b2 = readFile(dir + "/" + f);
            Limits l2;
            l2.maxPixels = 1000;
            setLimits(l2);
            Fail f2;
            Image im2;
            CHECK(!decode(Bytes{b2.data(), b2.size()}, 0, im2, f2) && f2.code == TooBig, "%s limit pixels: %d %s", f, f2.code, f2.message.c_str());
            setLimits(Limits{});
        }
        // a header that claims a huge picture
        std::vector<std::uint8_t> q = {'q', 'o', 'i', 'f', 0x7f, 0xff, 0xff, 0xff, 0x7f, 0xff, 0xff, 0xff, 4, 0};
        q.resize(64, 0);
        Fail f3;
        Image im3;
        CHECK(!decode(Bytes{q.data(), q.size()}, 0, im3, f3) && f3.code == TooBig, "huge qoi: %d", f3.code);
    }

    // ---- unknown and empty ----
    {
        std::vector<std::uint8_t> junk(300);
        std::mt19937 rng(7);
        for (auto& c : junk)
            c = static_cast<std::uint8_t>(rng());
        junk[0] = 'X';
        Image im;
        Fail fail;
        CHECK(!decode(Bytes{junk.data(), junk.size()}, 0, im, fail) && fail.code == UnknownFormat, "junk: %d", fail.code);
        CHECK(!decode(Bytes{nullptr, 0}, 0, im, fail) && fail.code == UnknownFormat, "empty: %d", fail.code);
    }

    // ---- encoders: round trips ----
    {
        auto png = readFile(dir + "/alpha.png");
        Image src;
        Fail fail;
        CHECK(decode(Bytes{png.data(), png.size()}, KeepColours, src, fail), "alpha.png: %s", fail.message.c_str());
        auto ph = readFile(dir + "/photo.png");
        Image photo;
        CHECK(decode(Bytes{ph.data(), ph.size()}, KeepColours, photo, fail), "photo.png: %s", fail.message.c_str());
        struct Case
        {
            int format;
            bool lossless;
            int quality;
            int maxd;
            double mean;
            bool alpha;
        };
        const Case cases[] = {{Png, true, 0, 0, 0, true},      {Qoi, true, 0, 0, 0, true},      {WebP, true, 0, 0, 0, true},
                              {Avif, true, 0, 0, 0, true},     {WebP, false, 90, 160, 2.5, true}, {Avif, false, 80, 160, 2.5, true},
                              {Jpeg, false, 90, 160, 2.5, false}, {Avif, false, 80, 160, 2.5, false}, {WebP, false, 90, 160, 2.5, false}};
        for (const Case& c : cases)
        {
            const Image& in = c.alpha ? src : photo;
            EncodeOptions o;
            o.format = c.format;
            o.lossless = c.lossless;
            o.quality = c.quality;
            std::vector<std::uint8_t> out;
            const auto t0 = std::chrono::steady_clock::now();
            const bool ok = encode(in.frames[0].rgba.data(), in.info.width, in.info.height, o, out, fail);
            const double took = ms(t0);
            CHECK(ok, "encode %s: %s", formatName(c.format), fail.message.c_str());
            if (!ok)
                continue;
            Image back;
            CHECK(decode(Bytes{out.data(), out.size()}, KeepColours, back, fail), "decode own %s: %s", formatName(c.format), fail.message.c_str());
            if (back.frames.empty())
                continue;
            const Diff d = diff(back.frames[0].rgba, in.frames[0].rgba, true);
            CHECK(d.max <= c.maxd && d.mean <= c.mean, "%s %s round trip: max %d mean %.3f", formatName(c.format), c.lossless ? "lossless" : "lossy",
                  d.max, d.mean);
            std::printf("encode %-5s %-8s %3dx%-3d -> %6zu bytes in %7.1f ms, back: max %d mean %.3f\n", formatName(c.format),
                        c.lossless ? "lossless" : "lossy", in.info.width, in.info.height, out.size(), took, d.max, d.mean);
            if (argc > 2)
            {
                std::ofstream(std::string(argv[2]) + "/own_" + std::to_string(c.format) + (c.lossless ? "_l" : "_q") + (c.alpha ? "_a" : "") + ".bin",
                              std::ios::binary)
                    .write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
            }
        }
        // premultiplied input
        {
            auto pm = src.frames[0].rgba;
            detail::premultiply(pm.data(), pm.size() / 4);
            EncodeOptions o;
            o.format = Png;
            o.premultiplied = true;
            std::vector<std::uint8_t> out;
            Image back;
            CHECK(encode(pm.data(), src.info.width, src.info.height, o, out, fail) && decode(Bytes{out.data(), out.size()}, 0, back, fail),
                  "premultiplied png: %s", fail.message.c_str());
            if (!back.frames.empty())
            {
                const Diff d = diff(back.frames[0].rgba, src.frames[0].rgba, true);
                // un-premultiplying loses precision where alpha is small
                CHECK(d.mean < 1.0, "premultiplied round trip mean %.3f", d.mean);
            }
        }
        // wrong input
        std::vector<std::uint8_t> out;
        EncodeOptions o;
        o.format = Heic;
        CHECK(!encode(src.frames[0].rgba.data(), 4, 4, o, out, fail) && fail.code == NotSupported, "heic encode: %d", fail.code);
        o.format = WebP;
        CHECK(!encode(src.frames[0].rgba.data(), 0, 4, o, out, fail) && fail.code == InvalidArgument, "zero size: %d", fail.code);
        CHECK(!encode(src.frames[0].rgba.data(), 20000, 4, o, out, fail) && fail.code == TooBig, "webp too wide: %d", fail.code);
    }

    // ---- animated WebP: encoder -> decoder ----
    {
        Fail fail;
        auto a = AnimEncoder::make(64, 48, 2, 90, true, 4, fail);
        CHECK(a != nullptr, "anim make: %s", fail.message.c_str());
        std::vector<std::vector<std::uint8_t>> frames;
        for (int f = 0; f < 6 && a; ++f)
        {
            auto bytes = readFile(dir + "/anim_" + std::to_string(f) + ".png");
            Image im;
            decode(Bytes{bytes.data(), bytes.size()}, KeepColours, im, fail);
            if (im.frames.empty())
                break;
            frames.push_back(im.frames[0].rgba);
            CHECK(a->add(im.frames[0].rgba.data(), 80 + f * 10, false, fail), "anim add: %s", fail.message.c_str());
        }
        std::vector<std::uint8_t> out;
        CHECK(a && a->finish(out, fail), "anim finish: %s", fail.message.c_str());
        Image back;
        CHECK(decode(Bytes{out.data(), out.size()}, 0, back, fail), "anim decode: %s", fail.message.c_str());
        CHECK(back.frames.size() == frames.size() && back.info.loops == 2, "anim frames %zu loops %d", back.frames.size(), back.info.loops);
        for (std::size_t f = 0; f < back.frames.size() && f < frames.size(); ++f)
        {
            CHECK(diff(back.frames[f].rgba, frames[f], true).max == 0, "anim frame %zu differs", f);
            CHECK(std::fabs(back.frames[f].milliseconds - (80 + f * 10.0)) < 0.5, "anim frame %zu lasts %.1f", f, back.frames[f].milliseconds);
        }
    }

    std::printf("%d passed, %d failed\nRESULT=%s\n", gPass, gFail, gFail ? "FAIL" : "PASS");
    return gFail ? 1 : 0;
}
