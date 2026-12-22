// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMImageFormatsInternal : NSObject
- (char*)__EXT_NATIVE__image_format_get_version;
- (char*)__EXT_NATIVE__image_format_library_versions;
- (double)__EXT_NATIVE__image_format_last_error_code;
- (char*)__EXT_NATIVE__image_format_last_error;
- (double)__EXT_NATIVE__image_format_can_decode:(double)format;
- (double)__EXT_NATIVE__image_format_can_encode:(double)format;
- (double)__EXT_NATIVE__image_format_detect:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (char*)__EXT_NATIVE__image_format_name:(double)format;
- (double)__EXT_NATIVE__image_format_set_limits:(double)max_width arg1:(double)max_height arg2:(double)max_pixels arg3:(double)max_frames arg4:(double)max_megabytes;
- (double)__EXT_NATIVE__image_format_is_ready;
- (double)__EXT_NATIVE__image_format_get_count;
- (double)__EXT_NATIVE__image_format_shutdown;
- (double)__EXT_NATIVE____image_format_info:(char*)__arg_buffer arg1:(double)__arg_buffer_length arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE____image_format_decode:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_decode_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_decode_file_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_image_info:(double)handle arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE____image_format_image_durations:(double)handle arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE____image_format_frame_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_encode:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_encode_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_anim_begin:(double)width arg1:(double)height arg2:(double)loop_count arg3:(double)quality arg4:(double)lossless arg5:(double)effort;
- (double)__EXT_NATIVE____image_format_anim_add:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_anim_end:(double)anim;
- (double)__EXT_NATIVE____image_format_encoded_size:(double)handle;
- (double)__EXT_NATIVE____image_format_encoded_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____image_format_free:(double)handle;
- (double)__EXT_NATIVE____image_format_error:(double)code arg1:(char*)text;
- (double)__EXT_NATIVE__GMImageFormats_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__GMImageFormats_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
@end

