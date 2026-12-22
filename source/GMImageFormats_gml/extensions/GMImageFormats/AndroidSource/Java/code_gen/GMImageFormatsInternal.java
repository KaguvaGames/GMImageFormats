package ${YYAndroidPackageName};
import static com.gamemaker.ExtensionCore.ExtBridge.GMImageFormatsBridge.*;
import java.lang.String;
import java.nio.ByteBuffer;

public class GMImageFormatsInternal extends RunnerSocial {
    public double __EXT_NATIVE__GMImageFormats_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__GMImageFormats_invocation_handler(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__GMImageFormats_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__GMImageFormats_queue_buffer(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__image_format_get_version()
    {
        return __EXT_JNI__image_format_get_version();
    }
    public String __EXT_NATIVE__image_format_library_versions()
    {
        return __EXT_JNI__image_format_library_versions();
    }
    public double __EXT_NATIVE__image_format_last_error_code()
    {
        return __EXT_JNI__image_format_last_error_code();
    }
    public String __EXT_NATIVE__image_format_last_error()
    {
        return __EXT_JNI__image_format_last_error();
    }
    public double __EXT_NATIVE__image_format_can_decode(double format)
    {
        return __EXT_JNI__image_format_can_decode(format);
    }
    public double __EXT_NATIVE__image_format_can_encode(double format)
    {
        return __EXT_JNI__image_format_can_encode(format);
    }
    public double __EXT_NATIVE__image_format_detect(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__image_format_detect(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__image_format_name(double format)
    {
        return __EXT_JNI__image_format_name(format);
    }
    public double __EXT_NATIVE__image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes)
    {
        return __EXT_JNI__image_format_set_limits(max_width, max_height, max_pixels, max_frames, max_megabytes);
    }
    public double __EXT_NATIVE__image_format_is_ready()
    {
        return __EXT_JNI__image_format_is_ready();
    }
    public double __EXT_NATIVE__image_format_get_count()
    {
        return __EXT_JNI__image_format_get_count();
    }
    public double __EXT_NATIVE__image_format_shutdown()
    {
        return __EXT_JNI__image_format_shutdown();
    }
    public double __EXT_NATIVE____image_format_info(ByteBuffer __arg_buffer, double __arg_buffer_length, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI____image_format_info(__arg_buffer, __arg_buffer_length, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE____image_format_decode(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_decode(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_decode_async(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_decode_async(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_decode_file_async(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_decode_file_async(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_image_info(double handle, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI____image_format_image_info(handle, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE____image_format_image_durations(double handle, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI____image_format_image_durations(handle, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE____image_format_frame_read(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_frame_read(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_encode(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_encode(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_encode_async(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_encode_async(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_anim_begin(double width, double height, double loop_count, double quality, double lossless, double effort)
    {
        return __EXT_JNI____image_format_anim_begin(width, height, loop_count, quality, lossless, effort);
    }
    public double __EXT_NATIVE____image_format_anim_add(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_anim_add(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_anim_end(double anim)
    {
        return __EXT_JNI____image_format_anim_end(anim);
    }
    public double __EXT_NATIVE____image_format_encoded_size(double handle)
    {
        return __EXT_JNI____image_format_encoded_size(handle);
    }
    public double __EXT_NATIVE____image_format_encoded_read(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI____image_format_encoded_read(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE____image_format_free(double handle)
    {
        return __EXT_JNI____image_format_free(handle);
    }
    public double __EXT_NATIVE____image_format_error(double code, String text)
    {
        return __EXT_JNI____image_format_error(code, text);
    }
}