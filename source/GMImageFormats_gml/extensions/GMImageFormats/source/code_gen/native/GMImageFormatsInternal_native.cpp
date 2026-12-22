// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMImageFormatsInternal_native.h"
#include "GMImageFormatsInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMImageFormats_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMImageFormats_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__image_format_get_version()
{
    static std::string __result;
    __result = image_format_get_version();
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__image_format_library_versions()
{
    static std::string __result;
    __result = image_format_library_versions();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__image_format_last_error_code()
{
    auto&& __result = image_format_last_error_code();
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__image_format_last_error()
{
    static std::string __result;
    __result = image_format_last_error();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__image_format_can_decode(double format)
{
    auto&& __result = image_format_can_decode(static_cast<double>(format));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__image_format_can_encode(double format)
{
    auto&& __result = image_format_can_encode(static_cast<double>(format));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__image_format_detect(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: bytes, type: Float64
    double bytes = gm::wire::codec::readValue<double>(__br);

    auto&& __result = image_format_detect(buffer, offset, bytes);
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__image_format_name(double format)
{
    static std::string __result;
    __result = image_format_name(static_cast<double>(format));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__image_format_set_limits(double max_width, double max_height, double max_pixels, double max_frames, double max_megabytes)
{
    auto&& __result = image_format_set_limits(static_cast<double>(max_width), static_cast<double>(max_height), static_cast<double>(max_pixels), static_cast<double>(max_frames), static_cast<double>(max_megabytes));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__image_format_is_ready()
{
    auto&& __result = image_format_is_ready();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__image_format_get_count()
{
    auto&& __result = image_format_get_count();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__image_format_shutdown()
{
    image_format_shutdown();
    return 0;
}

GMEXPORT double __EXT_NATIVE____image_format_info(char* __arg_buffer, double __arg_buffer_length, char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: bytes, type: Float64
    double bytes = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_info(buffer, offset, bytes);
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: Float64[]
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE____image_format_decode(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: bytes, type: Float64
    double bytes = gm::wire::codec::readValue<double>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_decode(buffer, offset, bytes, flags);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_decode_async(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: bytes, type: Float64
    double bytes = gm::wire::codec::readValue<double>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = __image_format_decode_async(buffer, offset, bytes, flags, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_decode_file_async(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: path, type: String
    std::string_view path = gm::wire::codec::readValue<std::string_view>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = __image_format_decode_file_async(path, flags, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_image_info(double handle, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = __image_format_image_info(static_cast<double>(handle));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: Float64[]
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE____image_format_image_durations(double handle, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = __image_format_image_durations(static_cast<double>(handle));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: Float64[]
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE____image_format_frame_read(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Float64
    double handle = gm::wire::codec::readValue<double>(__br);

    // field: frame, type: Float64
    double frame = gm::wire::codec::readValue<double>(__br);

    // field: destination, type: Buffer
    gm::wire::GMBuffer destination = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_frame_read(handle, frame, destination, offset);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_encode(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: width, type: Float64
    double width = gm::wire::codec::readValue<double>(__br);

    // field: height, type: Float64
    double height = gm::wire::codec::readValue<double>(__br);

    // field: format, type: Float64
    double format = gm::wire::codec::readValue<double>(__br);

    // field: quality, type: Float64
    double quality = gm::wire::codec::readValue<double>(__br);

    // field: lossless, type: Bool
    bool lossless = gm::wire::codec::readValue<bool>(__br);

    // field: effort, type: Float64
    double effort = gm::wire::codec::readValue<double>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_encode(buffer, offset, width, height, format, quality, lossless, effort, flags);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_encode_async(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: width, type: Float64
    double width = gm::wire::codec::readValue<double>(__br);

    // field: height, type: Float64
    double height = gm::wire::codec::readValue<double>(__br);

    // field: format, type: Float64
    double format = gm::wire::codec::readValue<double>(__br);

    // field: quality, type: Float64
    double quality = gm::wire::codec::readValue<double>(__br);

    // field: lossless, type: Bool
    bool lossless = gm::wire::codec::readValue<bool>(__br);

    // field: effort, type: Float64
    double effort = gm::wire::codec::readValue<double>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = __image_format_encode_async(buffer, offset, width, height, format, quality, lossless, effort, flags, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_anim_begin(double width, double height, double loop_count, double quality, double lossless, double effort)
{
    auto&& __result = __image_format_anim_begin(static_cast<double>(width), static_cast<double>(height), static_cast<double>(loop_count), static_cast<double>(quality), static_cast<bool>(lossless), static_cast<double>(effort));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_anim_add(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: anim, type: Float64
    double anim = gm::wire::codec::readValue<double>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: milliseconds, type: Float64
    double milliseconds = gm::wire::codec::readValue<double>(__br);

    // field: flags, type: Float64
    double flags = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_anim_add(anim, buffer, offset, milliseconds, flags);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_anim_end(double anim)
{
    auto&& __result = __image_format_anim_end(static_cast<double>(anim));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_encoded_size(double handle)
{
    auto&& __result = __image_format_encoded_size(static_cast<double>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_encoded_read(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Float64
    double handle = gm::wire::codec::readValue<double>(__br);

    // field: destination, type: Buffer
    gm::wire::GMBuffer destination = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    auto&& __result = __image_format_encoded_read(handle, destination, offset);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_free(double handle)
{
    auto&& __result = __image_format_free(static_cast<double>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____image_format_error(double code, char* text)
{
    auto&& __result = __image_format_error(static_cast<double>(code), text);
    return static_cast<double>(__result);
}

