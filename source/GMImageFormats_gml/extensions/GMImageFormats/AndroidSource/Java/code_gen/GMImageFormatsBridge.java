package com.gamemaker.ExtensionCore.ExtBridge;
import java.lang.String;
import java.nio.ByteBuffer;
import ${YYAndroidPackageName}.GMExtUtils;

public final class GMImageFormatsBridge {
    static {
        // this is the extension lib name
        System.loadLibrary("GMImageFormats");
        nativeRegister();
    }
    // this registers the native functions on the C++ layer
    private static native void nativeRegister();

    public static String __EXT_JAVA__GetExtensionOption(String extName, String optName)
    {
        return GMExtUtils.GetExtensionOption(extName, optName);
    }

    public static native double __EXT_JNI__GMImageFormats_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__GMImageFormats_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__image_format_get_version();
    public static native String __EXT_JNI__image_format_library_versions();
    public static native double __EXT_JNI__image_format_last_error_code();
    public static native String __EXT_JNI__image_format_last_error();
    public static native double __EXT_JNI__image_format_can_decode(double format);
    public static native double __EXT_JNI__image_format_can_encode(double format);
    public static native double __EXT_JNI__image_format_detect(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__image_format_name(double format);
    public static native double __EXT_JNI__image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes);
    public static native double __EXT_JNI__image_format_is_ready();
    public static native double __EXT_JNI__image_format_get_count();
    public static native double __EXT_JNI__image_format_shutdown();
    public static native double __EXT_JNI____image_format_info(ByteBuffer __arg_buffer, double __arg_buffer_length, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI____image_format_decode(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_decode_async(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_decode_file_async(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_image_info(double handle, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI____image_format_image_durations(double handle, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI____image_format_frame_read(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_encode(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_encode_async(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_anim_begin(double width, double height, double loop_count, double quality, double lossless, double effort);
    public static native double __EXT_JNI____image_format_anim_add(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_anim_end(double anim);
    public static native double __EXT_JNI____image_format_encoded_size(double handle);
    public static native double __EXT_JNI____image_format_encoded_read(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI____image_format_free(double handle);
    public static native double __EXT_JNI____image_format_error(double code, String text);
}