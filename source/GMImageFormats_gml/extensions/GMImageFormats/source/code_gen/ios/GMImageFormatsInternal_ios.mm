// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMImageFormatsInternal_ios.h"
#import "native/GMImageFormatsInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMImageFormatsInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMImageFormatsInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__image_format_get_version
{
    return __EXT_NATIVE__image_format_get_version();
}
- (char*)__EXT_NATIVE__image_format_library_versions
{
    return __EXT_NATIVE__image_format_library_versions();
}
- (double)__EXT_NATIVE__image_format_last_error_code
{
    return __EXT_NATIVE__image_format_last_error_code();
}
- (char*)__EXT_NATIVE__image_format_last_error
{
    return __EXT_NATIVE__image_format_last_error();
}
- (double)__EXT_NATIVE__image_format_can_decode:(double)format
{
    return __EXT_NATIVE__image_format_can_decode(format);
}
- (double)__EXT_NATIVE__image_format_can_encode:(double)format
{
    return __EXT_NATIVE__image_format_can_encode(format);
}
- (double)__EXT_NATIVE__image_format_detect:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__image_format_detect(__arg_buffer, __arg_buffer_length);
}
- (char*)__EXT_NATIVE__image_format_name:(double)format
{
    return __EXT_NATIVE__image_format_name(format);
}
- (double)__EXT_NATIVE__image_format_set_limits:(double)max_width arg1:(double)max_height arg2:(double)max_pixels arg3:(double)max_frames arg4:(double)max_megabytes
{
    return __EXT_NATIVE__image_format_set_limits(max_width, max_height, max_pixels, max_frames, max_megabytes);
}
- (double)__EXT_NATIVE__image_format_is_ready
{
    return __EXT_NATIVE__image_format_is_ready();
}
- (double)__EXT_NATIVE__image_format_get_count
{
    return __EXT_NATIVE__image_format_get_count();
}
- (double)__EXT_NATIVE__image_format_shutdown
{
    return __EXT_NATIVE__image_format_shutdown();
}
- (double)__EXT_NATIVE____image_format_info:(char*)__arg_buffer arg1:(double)__arg_buffer_length arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE____image_format_info(__arg_buffer, __arg_buffer_length, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE____image_format_decode:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_decode(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_decode_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_decode_async(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_decode_file_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_decode_file_async(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_image_info:(double)handle arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE____image_format_image_info(handle, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE____image_format_image_durations:(double)handle arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE____image_format_image_durations(handle, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE____image_format_frame_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_frame_read(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_encode:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_encode(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_encode_async:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_encode_async(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_anim_begin:(double)width arg1:(double)height arg2:(double)loop_count arg3:(double)quality arg4:(double)lossless arg5:(double)effort
{
    return __EXT_NATIVE____image_format_anim_begin(width, height, loop_count, quality, lossless, effort);
}
- (double)__EXT_NATIVE____image_format_anim_add:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_anim_add(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_anim_end:(double)anim
{
    return __EXT_NATIVE____image_format_anim_end(anim);
}
- (double)__EXT_NATIVE____image_format_encoded_size:(double)handle
{
    return __EXT_NATIVE____image_format_encoded_size(handle);
}
- (double)__EXT_NATIVE____image_format_encoded_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____image_format_encoded_read(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____image_format_free:(double)handle
{
    return __EXT_NATIVE____image_format_free(handle);
}
- (double)__EXT_NATIVE____image_format_error:(double)code arg1:(char*)text
{
    return __EXT_NATIVE____image_format_error(code, text);
}
- (double)__EXT_NATIVE__GMImageFormats_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMImageFormats_invocation_handler(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMImageFormats_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMImageFormats_queue_buffer(__arg_buffer, __arg_buffer_length);
}
@end

