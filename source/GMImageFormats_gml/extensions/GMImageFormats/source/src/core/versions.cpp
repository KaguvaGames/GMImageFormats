// The versions of the libraries inside.
#include "imageformats.h"

#include <avif/avif.h>
#include <jxl/decode.h>
#include <webp/decode.h>

extern "C" const char* aom_codec_version_str(void);

namespace gmif
{

std::string libraryVersions()
{
    auto v3 = [](int v) { return std::to_string((v >> 16) & 0xFF) + "." + std::to_string((v >> 8) & 0xFF) + "." + std::to_string(v & 0xFF); };
    const std::uint32_t j = JxlDecoderVersion();
    return "libwebp " + v3(WebPGetDecoderVersion()) + ", libavif " + avifVersion() + " with aom " + aom_codec_version_str() + ", libjxl " +
           std::to_string(j / 1000000) + "." + std::to_string(j / 1000 % 1000) + "." + std::to_string(j % 1000) +
           ", skcms, stb_image 2.30, stb_image_write 1.16, qoi; " + detail::osVersions();
}

} // namespace gmif
