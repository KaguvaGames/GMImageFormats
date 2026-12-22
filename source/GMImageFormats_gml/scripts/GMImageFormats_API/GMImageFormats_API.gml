// ##### extgen :: Auto-generated file do not edit!! #####

// #####################################################################
// # Macros
// #####################################################################

// #####################################################################
// # Enums
// #####################################################################

enum ImageFormatError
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
}

enum ImageFormatType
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
}

// #####################################################################
// # Constructors
// #####################################################################

// #####################################################################
// # Codecs
// #####################################################################

// #####################################################################
// # Functions
// #####################################################################

// Skipping function image_format_get_version (no wrapper is required)


// Skipping function image_format_library_versions (no wrapper is required)


// Skipping function image_format_last_error_code (no wrapper is required)


// Skipping function image_format_last_error (no wrapper is required)


// Skipping function image_format_can_decode (no wrapper is required)


// Skipping function image_format_can_encode (no wrapper is required)


/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _bytes
 * @returns {Real}
 */
function image_format_detect(_buffer, _offset, _bytes)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _bytes, type: Float64
    if (!is_numeric(_bytes)) show_error($"{_GMFUNCTION_} :: _bytes expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _bytes);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = __image_format_detect(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function image_format_name (no wrapper is required)


// Skipping function image_format_set_limits (no wrapper is required)


// Skipping function image_format_is_ready (no wrapper is required)


// Skipping function image_format_get_count (no wrapper is required)


// Skipping function image_format_shutdown (no wrapper is required)


/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _bytes
 * @returns {Array[Real]}
 */
function __image_format_info(_buffer, _offset, _bytes)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _bytes, type: Float64
    if (!is_numeric(_bytes)) show_error($"{_GMFUNCTION_} :: _bytes expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _bytes);

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_info(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__), buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    var __length__ = buffer_read(__ret_buffer__, buffer_u32);
    __result__ = array_create(__length__);
    for (var _i = 0; _i < __length__; ++_i)
    {
        __result__[_i] = buffer_read(__ret_buffer__, buffer_f64);
    }
    return __result__;
}

/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _bytes
 * @param {Real} _flags
 * @returns {Real}
 */
function __image_format_decode(_buffer, _offset, _bytes, _flags)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _bytes, type: Float64
    if (!is_numeric(_bytes)) show_error($"{_GMFUNCTION_} :: _bytes expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _bytes);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_decode(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _bytes
 * @param {Real} _flags
 * @param {Function} _callback
 * @returns {Real}
 */
function __image_format_decode_async(_buffer, _offset, _bytes, _flags, _callback)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMImageFormats_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _bytes, type: Float64
    if (!is_numeric(_bytes)) show_error($"{_GMFUNCTION_} :: _bytes expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _bytes);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_decode_async(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {String} _path
 * @param {Real} _flags
 * @param {Function} _callback
 * @returns {Real}
 */
function __image_format_decode_file_async(_path, _flags, _callback)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMImageFormats_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _path, type: String
    if (!is_string(_path)) show_error($"{_GMFUNCTION_} :: _path expected string", true);
    buffer_write(__args_buffer__, buffer_u32, string_byte_length(_path));
    buffer_write(__args_buffer__, buffer_string, _path);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = ____image_format_decode_file_async(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Real} _handle
 * @returns {Array[Real]}
 */
function __image_format_image_info(_handle)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = ____image_format_image_info(_handle, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    var __length__ = buffer_read(__ret_buffer__, buffer_u32);
    __result__ = array_create(__length__);
    for (var _i = 0; _i < __length__; ++_i)
    {
        __result__[_i] = buffer_read(__ret_buffer__, buffer_f64);
    }
    return __result__;
}

/**
 * @param {Real} _handle
 * @returns {Array[Real]}
 */
function __image_format_image_durations(_handle)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = ____image_format_image_durations(_handle, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    var __length__ = buffer_read(__ret_buffer__, buffer_u32);
    __result__ = array_create(__length__);
    for (var _i = 0; _i < __length__; ++_i)
    {
        __result__[_i] = buffer_read(__ret_buffer__, buffer_f64);
    }
    return __result__;
}

/**
 * @param {Real} _handle
 * @param {Real} _frame
 * @param {Id.Buffer} _destination
 * @param {Real} _offset
 * @returns {Real}
 */
function __image_format_frame_read(_handle, _frame, _destination, _offset)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _handle, type: Float64
    if (!is_numeric(_handle)) show_error($"{_GMFUNCTION_} :: _handle expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _handle);

    // param: _frame, type: Float64
    if (!is_numeric(_frame)) show_error($"{_GMFUNCTION_} :: _frame expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _frame);

    // param: _destination, type: Buffer
    if (!buffer_exists(_destination)) show_error($"{_GMFUNCTION_} :: _destination expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    __GMImageFormats_queue_buffer(buffer_get_address(_destination), buffer_get_size(_destination));
    var __return_value__ = ____image_format_frame_read(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _width
 * @param {Real} _height
 * @param {Real} _format
 * @param {Real} _quality
 * @param {Bool} _lossless
 * @param {Real} _effort
 * @param {Real} _flags
 * @returns {Real}
 */
function __image_format_encode(_buffer, _offset, _width, _height, _format, _quality, _lossless, _effort, _flags)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _width, type: Float64
    if (!is_numeric(_width)) show_error($"{_GMFUNCTION_} :: _width expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _width);

    // param: _height, type: Float64
    if (!is_numeric(_height)) show_error($"{_GMFUNCTION_} :: _height expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _height);

    // param: _format, type: Float64
    if (!is_numeric(_format)) show_error($"{_GMFUNCTION_} :: _format expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _format);

    // param: _quality, type: Float64
    if (!is_numeric(_quality)) show_error($"{_GMFUNCTION_} :: _quality expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _quality);

    // param: _lossless, type: Bool
    if (!is_bool(_lossless)) show_error($"{_GMFUNCTION_} :: _lossless expected bool", true);
    buffer_write(__args_buffer__, buffer_bool, _lossless);

    // param: _effort, type: Float64
    if (!is_numeric(_effort)) show_error($"{_GMFUNCTION_} :: _effort expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _effort);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_encode(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _width
 * @param {Real} _height
 * @param {Real} _format
 * @param {Real} _quality
 * @param {Bool} _lossless
 * @param {Real} _effort
 * @param {Real} _flags
 * @param {Function} _callback
 * @returns {Real}
 */
function __image_format_encode_async(_buffer, _offset, _width, _height, _format, _quality, _lossless, _effort, _flags, _callback)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMImageFormats_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _width, type: Float64
    if (!is_numeric(_width)) show_error($"{_GMFUNCTION_} :: _width expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _width);

    // param: _height, type: Float64
    if (!is_numeric(_height)) show_error($"{_GMFUNCTION_} :: _height expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _height);

    // param: _format, type: Float64
    if (!is_numeric(_format)) show_error($"{_GMFUNCTION_} :: _format expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _format);

    // param: _quality, type: Float64
    if (!is_numeric(_quality)) show_error($"{_GMFUNCTION_} :: _quality expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _quality);

    // param: _lossless, type: Bool
    if (!is_bool(_lossless)) show_error($"{_GMFUNCTION_} :: _lossless expected bool", true);
    buffer_write(__args_buffer__, buffer_bool, _lossless);

    // param: _effort, type: Float64
    if (!is_numeric(_effort)) show_error($"{_GMFUNCTION_} :: _effort expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _effort);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_encode_async(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function __image_format_anim_begin (no wrapper is required)


/**
 * @param {Real} _anim
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _milliseconds
 * @param {Real} _flags
 * @returns {Real}
 */
function __image_format_anim_add(_anim, _buffer, _offset, _milliseconds, _flags)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _anim, type: Float64
    if (!is_numeric(_anim)) show_error($"{_GMFUNCTION_} :: _anim expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _anim);

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _milliseconds, type: Float64
    if (!is_numeric(_milliseconds)) show_error($"{_GMFUNCTION_} :: _milliseconds expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _milliseconds);

    // param: _flags, type: Float64
    if (!is_numeric(_flags)) show_error($"{_GMFUNCTION_} :: _flags expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _flags);

    __GMImageFormats_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));
    var __return_value__ = ____image_format_anim_add(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function __image_format_anim_end (no wrapper is required)


// Skipping function __image_format_encoded_size (no wrapper is required)


/**
 * @param {Real} _handle
 * @param {Id.Buffer} _destination
 * @param {Real} _offset
 * @returns {Real}
 */
function __image_format_encoded_read(_handle, _destination, _offset)
{
    var __available__ = __GMImageFormats_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _handle, type: Float64
    if (!is_numeric(_handle)) show_error($"{_GMFUNCTION_} :: _handle expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _handle);

    // param: _destination, type: Buffer
    if (!buffer_exists(_destination)) show_error($"{_GMFUNCTION_} :: _destination expected Id.Buffer", true);

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    __GMImageFormats_queue_buffer(buffer_get_address(_destination), buffer_get_size(_destination));
    var __return_value__ = ____image_format_encoded_read(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function __image_format_free (no wrapper is required)


// Skipping function __image_format_error (no wrapper is required)


/// @ignore
function __GMImageFormats_get_decoders()
{
    static __decoders__ = [];
    return __decoders__;
}
/// @ignore
function __GMImageFormats_get_dispatcher()
{
    static __dispatcher__ = new __GMNativeFunctionDispatcher(function(_buffer, _size) {
        // tools/patch_callbacks_web.py
        var _n = __GMImageFormats_invocation_handler(_buffer, _size);
        if (_n > 0 && os_browser != browser_not_a_browser)
        {
            var _b = __ext_core_get_async_buffer(); // writes "undefined" over the first byte
            buffer_set_used_size(_b, _n);
            buffer_poke(_b, 0, buffer_u8, EXT_CORE_GM_TYPE_ARRAY);
        }
        return _n;
    }, __GMImageFormats_get_decoders());
    return __dispatcher__;
}
/// @ignore
function __GMImageFormats_is_available()
{
    static __available__ = extension_exists("GMImageFormats");
    return __available__;
}
// #####################################################################
// # Exports
// #####################################################################

#export ImageFormatError, ImageFormatType, image_format_detect, __image_format_info, __image_format_decode, __image_format_decode_async, __image_format_decode_file_async, __image_format_image_info, __image_format_image_durations, __image_format_frame_read, __image_format_encode, __image_format_encode_async, __image_format_anim_add, __image_format_encoded_read
