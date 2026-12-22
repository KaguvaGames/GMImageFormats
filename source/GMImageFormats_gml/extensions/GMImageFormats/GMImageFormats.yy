{
  "$GMExtension": "",
  "%Name": "GMImageFormats",
  "androidactivityinject": null,
  "androidclassname": "GMImageFormats",
  "androidcodeinjection": "",
  "androidinject": null,
  "androidmanifestinject": null,
  "androidPermissions": [],
  "androidProps": true,
  "androidsourcedir": "",
  "author": "",
  "classname": "GMImageFormats",
  "copyToTargets": -1,
  "description": "Pictures in WebP (animated too), AVIF, HEIC, JPEG XL, QOI, TGA, PSD into sprites, surfaces and buffers; WebP, AVIF, PNG, JPEG, QOI files out",
  "exportToGame": true,
  "extensionVersion": "1.0.0",
  "files": [
    {
      "$GMExtensionFile": "v1",
      "%Name": "",
      "constants": [],
      "copyToTargets": -1,
      "filename": "GMImageFormats.ext",
      "final": "image_format_shutdown",
      "functions": [
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_get_version",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {String}",
          "externalName": "__EXT_NATIVE__image_format_get_version",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_get_version",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_library_versions",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {String}",
          "externalName": "__EXT_NATIVE__image_format_library_versions",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_library_versions",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_last_error_code",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_last_error_code",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_last_error_code",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_last_error",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {String}",
          "externalName": "__EXT_NATIVE__image_format_last_error",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_last_error",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_can_decode",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} format\n@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_can_decode",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_can_decode",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_can_encode",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} format\n@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_can_encode",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_can_encode",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_detect",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_detect",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__image_format_detect",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_name",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} format\n@returns {String}",
          "externalName": "__EXT_NATIVE__image_format_name",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_name",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_set_limits",
          "argCount": 5,
          "args": [
            2,
            2,
            2,
            2,
            2
          ],
          "documentation": "@param {Real} max_width\n@param {Real} max_height\n@param {Real} max_pixels\n@param {Real} max_frames\n@param {Real} max_megabytes\n@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_set_limits",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_set_limits",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_is_ready",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_is_ready",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_is_ready",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_get_count",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_get_count",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_get_count",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "image_format_shutdown",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__image_format_shutdown",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "image_format_shutdown",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_info",
          "argCount": 4,
          "args": [
            1,
            2,
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_info",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_info",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_decode",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_decode",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_decode",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_decode_async",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_decode_async",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_decode_async",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_decode_file_async",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_decode_file_async",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_decode_file_async",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_image_info",
          "argCount": 3,
          "args": [
            2,
            1,
            2
          ],
          "documentation": "@param {Real} handle\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_image_info",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_image_info",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_image_durations",
          "argCount": 3,
          "args": [
            2,
            1,
            2
          ],
          "documentation": "@param {Real} handle\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_image_durations",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_image_durations",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_frame_read",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_frame_read",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_frame_read",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_encode",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_encode",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_encode",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_encode_async",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_encode_async",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_encode_async",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_anim_begin",
          "argCount": 6,
          "args": [
            2,
            2,
            2,
            2,
            2,
            2
          ],
          "documentation": "@param {Real} width\n@param {Real} height\n@param {Real} loop_count\n@param {Real} quality\n@param {Real} lossless\n@param {Real} effort\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_anim_begin",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "__image_format_anim_begin",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_anim_add",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_anim_add",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_anim_add",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_anim_end",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} anim\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_anim_end",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "__image_format_anim_end",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_encoded_size",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} handle\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_encoded_size",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "__image_format_encoded_size",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "____image_format_encoded_read",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_encoded_read",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "____image_format_encoded_read",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_free",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} handle\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_free",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "__image_format_free",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__image_format_error",
          "argCount": 2,
          "args": [
            2,
            1
          ],
          "documentation": "@param {Real} code\n@param {String} text\n@returns {Real}",
          "externalName": "__EXT_NATIVE____image_format_error",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "__image_format_error",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__GMImageFormats_invocation_handler",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _buffer_ptr\n@param {Real} _buffer_size",
          "externalName": "__EXT_NATIVE__GMImageFormats_invocation_handler",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__GMImageFormats_invocation_handler",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__GMImageFormats_queue_buffer",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _buffer_ptr\n@param {Real} _buffer_size",
          "externalName": "__EXT_NATIVE__GMImageFormats_queue_buffer",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__GMImageFormats_queue_buffer",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        }
      ],
      "init": "",
      "kind": 4,
      "name": "",
      "origname": "",
      "ProxyFiles": [
        {
          "$GMProxyFile": "",
          "%Name": "GMImageFormats.js",
          "name": "GMImageFormats.js",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 5
        },
        {
          "$GMProxyFile": "",
          "%Name": "GMImageFormats.dll",
          "name": "GMImageFormats.dll",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 6
        },
        {
          "$GMProxyFile": "",
          "%Name": "libGMImageFormats.dylib",
          "name": "libGMImageFormats.dylib",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 1
        },
        {
          "$GMProxyFile": "",
          "%Name": "libGMImageFormats.so",
          "name": "libGMImageFormats.so",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 7
        }
      ],
      "resourceType": "GMExtensionFile",
      "resourceVersion": "2.0",
      "uncompress": false,
      "usesRunnerInterface": false
    }
  ],
  "gradleinject": null,
  "hasConvertedCodeInjection": true,
  "helpfile": "",
  "HTML5CodeInjection": "",
  "html5Props": false,
  "IncludedResources": [],
  "installdir": "",
  "iosCocoaPodDependencies": "",
  "iosCocoaPods": "",
  "ioscodeinjection": "",
  "iosdelegatename": "",
  "iosplistinject": "",
  "iosProps": true,
  "iosSystemFrameworkEntries": [
    {
      "$GMExtensionFrameworkEntry": "",
      "%Name": "ImageIO.framework",
      "embed": 0,
      "name": "ImageIO.framework",
      "resourceType": "GMExtensionFrameworkEntry",
      "resourceVersion": "2.0",
      "weakReference": false
    },
    {
      "$GMExtensionFrameworkEntry": "",
      "%Name": "CoreGraphics.framework",
      "embed": 0,
      "name": "CoreGraphics.framework",
      "resourceType": "GMExtensionFrameworkEntry",
      "resourceVersion": "2.0",
      "weakReference": false
    }
  ],
  "iosThirdPartyFrameworkEntries": [
    {
      "$GMExtensionFrameworkEntry": "",
      "%Name": "GMImageFormats.xcframework",
      "embed": 0,
      "name": "GMImageFormats.xcframework",
      "resourceType": "GMExtensionFrameworkEntry",
      "resourceVersion": "2.0",
      "weakReference": false
    }
  ],
  "license": "Free, also in sold games; credit \u0022Uses GMImageFormats by Kaguva Games\u0022",
  "maccompilerflags": "",
  "maclinkerflags": "-ObjC",
  "macsourcedir": "",
  "name": "GMImageFormats",
  "options": [],
  "optionsFile": "options.json",
  "packageId": "",
  "parent": {
    "name": "GMImageFormats",
    "path": "folders/GMImageFormats.yy"
  },
  "productId": "",
  "resourceType": "GMExtension",
  "resourceVersion": "2.0",
  "sourcedir": "",
  "supportedTargets": -1,
  "tvosclassname": null,
  "tvosCocoaPodDependencies": "",
  "tvosCocoaPods": "",
  "tvoscodeinjection": "",
  "tvosdelegatename": null,
  "tvosmaccompilerflags": "",
  "tvosmaclinkerflags": "",
  "tvosplistinject": null,
  "tvosProps": false,
  "tvosSystemFrameworkEntries": [],
  "tvosThirdPartyFrameworkEntries": []
}