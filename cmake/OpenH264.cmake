# The first cpp_sources list in each pinned upstream Meson file is the
# architecture-independent implementation. Fail closed if its format changes.
set(_codec "${openh264_source_SOURCE_DIR}/codec")
foreach(_module common decoder encoder processing)
    set(_openh264_sources)
    set(_dir "${openh264_source_SOURCE_DIR}/codec/${_module}")
    file(READ "${_dir}/meson.build" _manifest)
    string(REGEX MATCH "^cpp_sources = \\[[^]]+\\]" _list "${_manifest}")
    if(NOT _list)
        message(FATAL_ERROR "Cannot read OpenH264 source list: ${_module}")
    endif()
    string(REGEX MATCHALL "'[^']+\\.cpp'" _files "${_list}")
    foreach(_file IN LISTS _files)
        string(REPLACE "'" "" _file "${_file}")
        list(APPEND _openh264_sources "${_dir}/${_file}")
    endforeach()
    add_library(openh264_${_module} OBJECT ${_openh264_sources})
    target_include_directories(openh264_${_module} PRIVATE
        "${_codec}/api/wels" "${_codec}/common/inc"
        "${_codec}/${_module}/core/inc" "${_codec}/${_module}/plus/inc"
        "${_codec}/processing/interface" "${_codec}/processing/src/common"
        "${_codec}/processing/src/adaptivequantization" "${_codec}/processing/src/downsample"
        "${_codec}/processing/src/scrolldetection" "${_codec}/processing/src/vaacalc")
endforeach()

add_library(meetplace_openh264 STATIC
    $<TARGET_OBJECTS:openh264_common> $<TARGET_OBJECTS:openh264_decoder>
    $<TARGET_OBJECTS:openh264_encoder> $<TARGET_OBJECTS:openh264_processing>)
target_include_directories(meetplace_openh264 PUBLIC "${_codec}/api")
find_package(Threads REQUIRED)
target_link_libraries(meetplace_openh264 PRIVATE Threads::Threads)
