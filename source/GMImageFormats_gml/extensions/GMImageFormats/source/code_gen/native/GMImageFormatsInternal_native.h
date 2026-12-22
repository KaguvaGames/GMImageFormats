// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class ImageFormatError : std::int32_t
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

    enum class ImageFormatType : std::int32_t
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
        Bmp = 11
    };

}


namespace gm_structs
{

}

namespace gm::wire::codec
{
}

namespace gm::wire::details
{
}

std::string image_format_get_version();
std::string image_format_library_versions();
std::int32_t image_format_last_error_code();
std::string image_format_last_error();
bool image_format_can_decode(double format);
bool image_format_can_encode(double format);
std::int32_t image_format_detect(gm::wire::GMBuffer buffer, double offset, double bytes);
std::string image_format_name(double format);
std::int32_t image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes);
bool image_format_is_ready();
std::int32_t image_format_get_count();
void image_format_shutdown();
std::vector<double> __image_format_info(gm::wire::GMBuffer buffer, double offset, double bytes);
double __image_format_decode(gm::wire::GMBuffer buffer, double offset, double bytes, double flags);
double __image_format_decode_async(gm::wire::GMBuffer buffer, double offset, double bytes, double flags, const gm::wire::GMFunction& callback);
double __image_format_decode_file_async(std::string_view path, double flags, const gm::wire::GMFunction& callback);
std::vector<double> __image_format_image_info(double handle);
std::vector<double> __image_format_image_durations(double handle);
std::int32_t __image_format_frame_read(double handle, double frame, gm::wire::GMBuffer destination, double offset);
double __image_format_encode(gm::wire::GMBuffer buffer, double offset, double width, double height, double format, double quality, bool lossless, double effort, double flags);
double __image_format_encode_async(gm::wire::GMBuffer buffer, double offset, double width, double height, double format, double quality, bool lossless, double effort, double flags, const gm::wire::GMFunction& callback);
double __image_format_anim_begin(double width, double height, double loop_count, double quality, bool lossless, double effort);
std::int32_t __image_format_anim_add(double anim, gm::wire::GMBuffer buffer, double offset, double milliseconds, double flags);
double __image_format_anim_end(double anim);
double __image_format_encoded_size(double handle);
std::int32_t __image_format_encoded_read(double handle, gm::wire::GMBuffer destination, double offset);
std::int32_t __image_format_free(double handle);
std::int32_t __image_format_error(double code, std::string_view text);
