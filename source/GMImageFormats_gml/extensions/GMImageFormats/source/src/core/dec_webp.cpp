// WebP, also animated: libwebp's demuxer and animation decoder (it puts the frames together on the canvas).
#include "imageformats.h"

#include <webp/decode.h>
#include <webp/demux.h>

#include <cstring>

namespace gmif::detail
{

namespace
{
struct Demux
{
    WebPDemuxer* d = nullptr;
    explicit Demux(Bytes b)
    {
        WebPData data{b.p, b.n};
        d = WebPDemux(&data);
    }
    ~Demux()
    {
        if (d)
            WebPDemuxDelete(d);
    }
};

void fill(WebPDemuxer* d, Bytes b, Info& out)
{
    out.width = static_cast<int>(WebPDemuxGetI(d, WEBP_FF_CANVAS_WIDTH));
    out.height = static_cast<int>(WebPDemuxGetI(d, WEBP_FF_CANVAS_HEIGHT));
    out.frames = static_cast<int>(WebPDemuxGetI(d, WEBP_FF_FRAME_COUNT));
    const std::uint32_t flags = WebPDemuxGetI(d, WEBP_FF_FORMAT_FLAGS);
    out.animated = (flags & ANIMATION_FLAG) != 0;
    out.loops = out.animated ? static_cast<int>(WebPDemuxGetI(d, WEBP_FF_LOOP_COUNT)) : 0;
    out.icc = (flags & ICCP_FLAG) != 0;
    out.alpha = (flags & ALPHA_FLAG) != 0;
    if (!out.alpha && !out.animated)
    {
        WebPBitstreamFeatures f;
        if (WebPGetFeatures(b.p, b.n, &f) == VP8_STATUS_OK)
            out.alpha = f.has_alpha != 0;
    }
    if (out.frames < 1)
        out.frames = 1;
}
} // namespace

bool infoWebP(Bytes b, Info& out, Fail& fail)
{
    Demux dm(b);
    if (!dm.d)
        return fail.set(Damaged, "a damaged WebP file");
    fill(dm.d, b, out);
    out.format = WebP;
    return true;
}

bool decodeWebP(Bytes b, int flags, Image& out, Fail& fail)
{
    {
        Demux dm(b);
        if (!dm.d)
            return fail.set(Damaged, "a damaged WebP file");
        fill(dm.d, b, out.info);
    }
    out.info.format = WebP;
    if (flags & FirstFrameOnly)
        out.info.frames = 1;
    if (!checkSize(out.info, fail))
        return false;

    WebPAnimDecoderOptions opt;
    if (!WebPAnimDecoderOptionsInit(&opt))
        return fail.set(Internal, "libwebp doesn't match its header");
    opt.color_mode = MODE_RGBA;
    opt.use_threads = 0;
    WebPData data{b.p, b.n};
    WebPAnimDecoder* dec = WebPAnimDecoderNew(&data, &opt);
    if (!dec)
        return fail.set(Damaged, "a damaged WebP file");
    struct Del
    {
        WebPAnimDecoder* d;
        ~Del() { WebPAnimDecoderDelete(d); }
    } del{dec};

    WebPAnimInfo ai;
    if (!WebPAnimDecoderGetInfo(dec, &ai) || int(ai.canvas_width) != out.info.width || int(ai.canvas_height) != out.info.height)
        return fail.set(Damaged, "a damaged WebP file");
    const int count = out.info.frames;
    if (!allocFrames(out, count, fail))
        return false;
    const std::size_t bytes = std::size_t(out.info.width) * out.info.height * 4;
    int prev = 0, n = 0;
    while (n < count && WebPAnimDecoderHasMoreFrames(dec))
    {
        std::uint8_t* buf = nullptr;
        int ts = 0;
        if (!WebPAnimDecoderGetNext(dec, &buf, &ts) || !buf)
            return fail.set(Damaged, "a damaged WebP frame (" + std::to_string(n + 1) + ")");
        std::memcpy(out.frames[n].rgba.data(), buf, bytes);
        out.frames[n].milliseconds = out.info.animated ? ts - prev : 0;
        prev = ts;
        ++n;
    }
    if (n == 0)
        return fail.set(Damaged, "the WebP file has no frame");
    out.frames.resize(n);

    // A colour profile
    if (out.info.icc && !(flags & KeepColours))
    {
        const WebPDemuxer* d = WebPAnimDecoderGetDemuxer(dec);
        WebPChunkIterator it;
        if (WebPDemuxGetChunk(d, "ICCP", 1, &it))
        {
            if (!iccIsSrgb(it.chunk.bytes, it.chunk.size))
                for (auto& f : out.frames)
                    iccToSrgb(it.chunk.bytes, it.chunk.size, f.rgba.data(), f.rgba.size() / 4);
            WebPDemuxReleaseChunkIterator(&it);
        }
    }
    return true;
}

} // namespace gmif::detail
