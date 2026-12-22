// JPEG XL, also animated: libjxl's decoder, with its colour management (skcms) for the conversion to sRGB.
#include "imageformats.h"

#include <jxl/cms.h>
#include <jxl/decode.h>

#include <cstring>

namespace gmif::detail
{

namespace
{
struct Dec
{
    JxlDecoder* d = JxlDecoderCreate(nullptr);
    ~Dec()
    {
        if (d)
            JxlDecoderDestroy(d);
    }
};

void fillBasic(const JxlBasicInfo& bi, Info& out)
{
    out.format = Jxl;
    out.width = static_cast<int>(bi.xsize);
    out.height = static_cast<int>(bi.ysize);
    out.alpha = bi.alpha_bits > 0;
    out.animated = bi.have_animation != JXL_FALSE;
    out.loops = out.animated ? static_cast<int>(bi.animation.num_loops) : 0;
    out.bitDepth = static_cast<int>(bi.bits_per_sample);
    out.hdr = bi.intensity_target > 255.0f;
}

// Runs the decoder. pixels == nullptr: only the facts (frames are counted, not decoded).
bool run(Bytes b, int flags, Info& info, Image* img, Fail& fail)
{
    Dec dec;
    if (!dec.d)
        return fail.set(OutOfMemory, "not enough memory");
    int events = JXL_DEC_BASIC_INFO | JXL_DEC_COLOR_ENCODING | JXL_DEC_FRAME;
    if (img)
        events |= JXL_DEC_FULL_IMAGE;
    if (JxlDecoderSubscribeEvents(dec.d, events) != JXL_DEC_SUCCESS)
        return fail.set(Internal, "libjxl refused its settings");
    JxlDecoderSetCms(dec.d, *JxlGetDefaultCms());
    JxlDecoderSetInput(dec.d, b.p, b.n);
    JxlDecoderCloseInput(dec.d);

    JxlBasicInfo bi{};
    const JxlPixelFormat format{4, JXL_TYPE_UINT8, JXL_NATIVE_ENDIAN, 0};
    double tick = 0;
    int frames = 0;
    std::vector<double> durations;
    const bool keep = (flags & KeepColours) != 0;
    for (int guard = 0; guard < 10000000; ++guard)
    {
        const JxlDecoderStatus s = JxlDecoderProcessInput(dec.d);
        switch (s)
        {
        case JXL_DEC_ERROR: return fail.set(Damaged, "a damaged JPEG XL file");
        case JXL_DEC_NEED_MORE_INPUT: return fail.set(Damaged, "the JPEG XL file ends too early");
        case JXL_DEC_BASIC_INFO:
            if (JxlDecoderGetBasicInfo(dec.d, &bi) != JXL_DEC_SUCCESS)
                return fail.set(Damaged, "a damaged JPEG XL file");
            fillBasic(bi, info);
            if (bi.have_animation && bi.animation.tps_numerator)
                tick = 1000.0 * bi.animation.tps_denominator / bi.animation.tps_numerator;
            {
                Info probe = info; // frames not known yet: check the size of one
                probe.frames = 1;
                if (!checkSize(probe, fail))
                    return false;
            }
            if (!keep && bi.intensity_target > 255.0f)
                JxlDecoderSetDesiredIntensityTarget(dec.d, 255.0f);
            break;
        case JXL_DEC_COLOR_ENCODING:
        {
            JxlColorEncoding enc;
            info.icc = JxlDecoderGetColorAsEncodedProfile(dec.d, JXL_COLOR_PROFILE_TARGET_ORIGINAL, &enc) != JXL_DEC_SUCCESS;
            if (!info.icc && (enc.transfer_function == JXL_TRANSFER_FUNCTION_PQ || enc.transfer_function == JXL_TRANSFER_FUNCTION_HLG))
                info.hdr = true;
            if (!keep)
            {
                // sRGB, as JxlColorEncodingSetToSRGB (in libjxl's encoder, which isn't inside) makes it
                JxlColorEncoding srgb{};
                srgb.color_space = JXL_COLOR_SPACE_RGB;
                srgb.white_point = JXL_WHITE_POINT_D65;
                srgb.primaries = JXL_PRIMARIES_SRGB;
                srgb.transfer_function = JXL_TRANSFER_FUNCTION_SRGB;
                srgb.rendering_intent = JXL_RENDERING_INTENT_PERCEPTUAL;
                JxlDecoderSetPreferredColorProfile(dec.d, &srgb); // refused when it can't: then the file's own colours
            }
            break;
        }
        case JXL_DEC_FRAME:
        {
            JxlFrameHeader fh;
            if (JxlDecoderGetFrameHeader(dec.d, &fh) != JXL_DEC_SUCCESS)
                return fail.set(Damaged, "a damaged JPEG XL frame");
            durations.push_back(bi.have_animation ? fh.duration * tick : 0);
            ++frames;
            if (frames > limits().maxFrames)
                return fail.set(TooBig, "the picture has more frames than the limit");
            if (img)
            {
                Info probe = info;
                probe.frames = frames;
                if (!checkSize(probe, fail))
                    return false;
                Frame f;
                try
                {
                    f.rgba.assign(std::size_t(info.width) * info.height * 4, 0);
                }
                catch (const std::bad_alloc&)
                {
                    return fail.set(OutOfMemory, "not enough memory for the pixels");
                }
                f.milliseconds = durations.back();
                img->frames.push_back(std::move(f));
            }
            break;
        }
        case JXL_DEC_NEED_IMAGE_OUT_BUFFER:
        {
            if (!img || img->frames.empty())
                return fail.set(Internal, "libjxl wants pixels at the wrong time");
            auto& px = img->frames.back().rgba;
            if (JxlDecoderSetImageOutBuffer(dec.d, &format, px.data(), px.size()) != JXL_DEC_SUCCESS)
                return fail.set(Internal, "libjxl refused the pixel buffer");
            break;
        }
        case JXL_DEC_FULL_IMAGE:
            if (img && (flags & FirstFrameOnly))
            {
                info.frames = 1;
                return true;
            }
            break;
        case JXL_DEC_SUCCESS:
            info.frames = frames > 0 ? frames : 1;
            if (img && img->frames.empty())
                return fail.set(Damaged, "the JPEG XL file has no frame");
            return true;
        default: break;
        }
    }
    return fail.set(Damaged, "a damaged JPEG XL file");
}
} // namespace

bool infoJxl(Bytes b, Info& out, Fail& fail) { return run(b, KeepColours, out, nullptr, fail); }

bool decodeJxl(Bytes b, int flags, Image& out, Fail& fail)
{
    if (!run(b, flags, out.info, &out, fail))
        return false;
    out.info.frames = static_cast<int>(out.frames.size());
    return true;
}

} // namespace gmif::detail
