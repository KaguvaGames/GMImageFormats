// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMImageFormats_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMImageFormats_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__image_format_get_version();
GMEXPORT char* __EXT_NATIVE__image_format_library_versions();
GMEXPORT double __EXT_NATIVE__image_format_last_error_code();
GMEXPORT char* __EXT_NATIVE__image_format_last_error();
GMEXPORT double __EXT_NATIVE__image_format_can_decode(double format);
GMEXPORT double __EXT_NATIVE__image_format_can_encode(double format);
GMEXPORT double __EXT_NATIVE__image_format_detect(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT char* __EXT_NATIVE__image_format_name(double format);
GMEXPORT double __EXT_NATIVE__image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes);
GMEXPORT double __EXT_NATIVE__image_format_is_ready();
GMEXPORT double __EXT_NATIVE__image_format_get_count();
GMEXPORT double __EXT_NATIVE__image_format_shutdown();
GMEXPORT double __EXT_NATIVE____image_format_info(char* __arg_buffer, double __arg_buffer_length, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_decode(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_decode_async(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_decode_file_async(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_image_info(double handle, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_image_durations(double handle, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_frame_read(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_encode(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_encode_async(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_anim_begin(double width, double height, double loop_count, double quality, double lossless, double effort);
GMEXPORT double __EXT_NATIVE____image_format_anim_add(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_anim_end(double anim);
GMEXPORT double __EXT_NATIVE____image_format_encoded_size(double handle);
GMEXPORT double __EXT_NATIVE____image_format_encoded_read(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____image_format_free(double handle);
GMEXPORT double __EXT_NATIVE____image_format_error(double code, char* text);

