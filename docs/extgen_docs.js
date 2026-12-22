/**
 * @function_partial image_format_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial image_format_library_versions
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial image_format_last_error_code
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial image_format_last_error
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial image_format_can_decode
 * @param {Real} format
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial image_format_can_encode
 * @param {Real} format
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial image_format_detect
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} bytes
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial image_format_name
 * @param {Real} format
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial image_format_set_limits
 * @param {Real} max_width
 * @param {Real} max_height
 * @param {Real} max_pixels
 * @param {Real} max_frames
 * @param {Real} max_megabytes
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial image_format_is_ready
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial image_format_get_count
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial image_format_shutdown
 * @function_end
 */

/**
 * @function_partial __image_format_info
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} bytes
 * @returns {Array[Real]}
 * @function_end
 */

/**
 * @function_partial __image_format_decode
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} bytes
 * @param {Real} flags
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_decode_async
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} bytes
 * @param {Real} flags
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_decode_file_async
 * @param {String} path
 * @param {Real} flags
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_image_info
 * @param {Real} handle
 * @returns {Array[Real]}
 * @function_end
 */

/**
 * @function_partial __image_format_image_durations
 * @param {Real} handle
 * @returns {Array[Real]}
 * @function_end
 */

/**
 * @function_partial __image_format_frame_read
 * @param {Real} handle
 * @param {Real} frame
 * @param {Buffer} destination
 * @param {Real} offset
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_encode
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} width
 * @param {Real} height
 * @param {Real} format
 * @param {Real} quality
 * @param {Bool} lossless
 * @param {Real} effort
 * @param {Real} flags
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_encode_async
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} width
 * @param {Real} height
 * @param {Real} format
 * @param {Real} quality
 * @param {Bool} lossless
 * @param {Real} effort
 * @param {Real} flags
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_anim_begin
 * @param {Real} width
 * @param {Real} height
 * @param {Real} loop_count
 * @param {Real} quality
 * @param {Bool} lossless
 * @param {Real} effort
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_anim_add
 * @param {Real} anim
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} milliseconds
 * @param {Real} flags
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_anim_end
 * @param {Real} anim
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_encoded_size
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_encoded_read
 * @param {Real} handle
 * @param {Buffer} destination
 * @param {Real} offset
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_free
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __image_format_error
 * @param {Real} code
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @enum_partial ImageFormatError
 * @member Ok
 * @member InvalidHandle
 * @member InvalidArgument
 * @member UnknownFormat
 * @member Damaged
 * @member TooBig
 * @member OutOfMemory
 * @member NotSupported
 * @member FileNotFound
 * @member AsyncOnly
 * @member Internal
 * @enum_end
 */

/**
 * @enum_partial ImageFormatType
 * @member Unknown
 * @member Png
 * @member Jpeg
 * @member Gif
 * @member WebP
 * @member Avif
 * @member Heic
 * @member Jxl
 * @member Qoi
 * @member Tga
 * @member Psd
 * @member Bmp
 * @enum_end
 */

