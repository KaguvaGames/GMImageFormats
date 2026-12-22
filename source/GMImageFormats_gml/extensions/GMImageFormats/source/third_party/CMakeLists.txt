cmake_minimum_required(VERSION 3.18)

# =============================================================================
# third_party: the codecs. tools/vendor.py puts them here (only the files that are built); versions and licences are in
# LICENSE-THIRD-PARTY.txt.
#  - libwebp 1.6.0: WebP and animated WebP, read and write
#  - libavif 1.4.2 + aom 3.15.3 (generic C, no assembler): AVIF, read and write
#  - libjxl 0.13.0 (decoder only) + highway + brotli (decoder): JPEG XL, read
#  - skcms: colour profiles -> sRGB (SKCMS_PORTABLE: the same numbers on every processor)
#  - stb_image / stb_image_write: PNG, JPEG, GIF, BMP, TGA, PSD; qoi.h: QOI
# Each is an OBJECT library whose objects go straight into our library (EXT_MAIN_TARGET): static libraries (iOS) do not
# absorb the static libraries they link.
# =============================================================================

# extgen's project() turns on only C++: without C, CMake leaves the .c files out without a word
enable_language(C)

add_library(ext_third_party INTERFACE)
set(TP "${CMAKE_CURRENT_LIST_DIR}")
if(NOT EXT_MAIN_TARGET)
  set(EXT_MAIN_TARGET "${PROJECT_NAME}")
endif()

if(MSVC)
  set(TP_FLAGS /W0 /O2 /Gy /Gw /fp:precise /utf-8)
  set(TP_DEFS _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
  set(TP_FLAGS -w -O2 -ffunction-sections -fdata-sections -ffp-contract=off "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.")
  set(TP_DEFS "")
endif()

function(tp_object name)
  cmake_parse_arguments(A "" "" "SOURCES;INCLUDES;DEFINES" ${ARGN})
  add_library(${name} OBJECT ${A_SOURCES})
  set_target_properties(${name} PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden
                                           VISIBILITY_INLINES_HIDDEN ON CXX_STANDARD 17 C_STANDARD 11)
  target_include_directories(${name} PRIVATE ${A_INCLUDES})
  target_compile_definitions(${name} PRIVATE ${TP_DEFS} ${A_DEFINES} $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
  target_compile_options(${name} PRIVATE ${TP_FLAGS})
  target_sources(${EXT_MAIN_TARGET} PRIVATE $<TARGET_OBJECTS:${name}>)
endfunction()

# --- libwebp (+ sharpyuv, which its encoder uses) -------------------------------------------------------------------
file(GLOB WEBP_SRCS "${TP}/libwebp/src/dec/*.c" "${TP}/libwebp/src/demux/*.c" "${TP}/libwebp/src/dsp/*.c" "${TP}/libwebp/src/enc/*.c"
     "${TP}/libwebp/src/mux/*.c" "${TP}/libwebp/src/utils/*.c" "${TP}/libwebp/sharpyuv/*.c")
tp_object(tp_webp SOURCES ${WEBP_SRCS} INCLUDES "${TP}/libwebp" "${TP}/libwebp/src")

# --- aom (AV1, for libavif) ------------------------------------------------------------------------------------------
file(STRINGS "${TP}/aom/sources.txt" AOM_LIST)
list(TRANSFORM AOM_LIST PREPEND "${TP}/aom/")
tp_object(tp_aom SOURCES ${AOM_LIST} INCLUDES "${TP}/aom" "${TP}/aom/config")

# --- libavif ---------------------------------------------------------------------------------------------------------
file(GLOB AVIF_SRCS "${TP}/libavif/src/*.c")
# libavif's own copy of libyuv's scaler (what it uses when there is no libyuv). A target of its own: libyuv's scale.c
# and libavif's scale.c in one target would overwrite each other's scale.o in Xcode (iOS)
set(YUV_SRCS "")
foreach(f scale scale_common scale_any row_common planar_functions)
  list(APPEND YUV_SRCS "${TP}/libavif/third_party/libyuv/source/${f}.c")
endforeach()
tp_object(tp_yuv SOURCES ${YUV_SRCS} INCLUDES "${TP}/libavif/third_party/libyuv/include")
set(AVIF_DEFS AVIF_CODEC_AOM=1 AVIF_CODEC_AOM_DECODE=1 AVIF_CODEC_AOM_ENCODE=1)
tp_object(tp_avif SOURCES ${AVIF_SRCS} INCLUDES "${TP}/libavif/include" "${TP}/libavif/third_party/libyuv/include" "${TP}/aom" "${TP}/aom/config" DEFINES ${AVIF_DEFS})

# --- skcms -----------------------------------------------------------------------------------------------------------
tp_object(tp_skcms SOURCES "${TP}/skcms/skcms.cc" "${TP}/skcms/src/skcms_TransformBaseline.cc" INCLUDES "${TP}/skcms"
          DEFINES SKCMS_PORTABLE=1 SKCMS_DISABLE_HSW=1 SKCMS_DISABLE_SKX=1)

# --- brotli (decoder) ------------------------------------------------------------------------------------------------
file(GLOB BROTLI_SRCS "${TP}/brotli/c/common/*.c" "${TP}/brotli/c/dec/*.c")
tp_object(tp_brotli SOURCES ${BROTLI_SRCS} INCLUDES "${TP}/brotli/c/include")

# --- highway ---------------------------------------------------------------------------------------------------------
set(HWY_SRCS abort.cc aligned_allocator.cc per_target.cc print.cc targets.cc)
list(TRANSFORM HWY_SRCS PREPEND "${TP}/highway/hwy/")
set(HWY_DEFS HWY_STATIC_DEFINE)
if(EMSCRIPTEN)
  list(APPEND HWY_DEFS HWY_COMPILE_ONLY_EMU128)
endif()
tp_object(tp_hwy SOURCES ${HWY_SRCS} INCLUDES "${TP}/highway" DEFINES ${HWY_DEFS})

# --- libjxl (decoder) ------------------------------------------------------------------------------------------------
include("${TP}/libjxl/lib/jxl_lists.cmake")
set(JXL_LIST ${JPEGXL_INTERNAL_BASE_SOURCES} ${JPEGXL_INTERNAL_CMS_SOURCES} ${JPEGXL_INTERNAL_DEC_SOURCES} ${JPEGXL_INTERNAL_DEC_BOX_SOURCES})
list(FILTER JXL_LIST INCLUDE REGEX "\\.cc$")
list(TRANSFORM JXL_LIST PREPEND "${TP}/libjxl/lib/")
set(JXL_DEFS JXL_STATIC_DEFINE JXL_CMS_STATIC_DEFINE JPEGXL_ENABLE_SKCMS=1 JPEGXL_ENABLE_BOXES=1 JPEGXL_ENABLE_TRANSCODE_JPEG=0
    SKCMS_PORTABLE=1 ${HWY_DEFS})
tp_object(tp_jxl SOURCES ${JXL_LIST} INCLUDES "${TP}/libjxl" "${TP}/libjxl/lib/include" "${TP}/gen" "${TP}/highway"
          "${TP}/brotli/c/include" "${TP}/skcms" DEFINES ${JXL_DEFS})

# --- what our own code sees ------------------------------------------------------------------------------------------
# SYSTEM: our strict build must not see warnings from the headers
target_include_directories(ext_third_party SYSTEM INTERFACE "${TP}/libwebp/src" "${TP}/libavif/include" "${TP}/libjxl/lib/include"
                           "${TP}/gen" "${TP}/skcms" "${TP}/stb" "${TP}/qoi")
target_compile_definitions(ext_third_party INTERFACE JXL_STATIC_DEFINE JXL_CMS_STATIC_DEFINE)

if(WIN32)
  target_link_libraries(ext_third_party INTERFACE windowscodecs ole32)
elseif(APPLE)
  target_link_libraries(ext_third_party INTERFACE "-framework ImageIO" "-framework CoreGraphics" "-framework CoreFoundation")
elseif(UNIX)
  target_link_libraries(ext_third_party INTERFACE m dl)
  if(NOT ANDROID)
    target_link_libraries(ext_third_party INTERFACE pthread)
  endif()
endif()
