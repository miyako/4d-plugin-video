# Gate 0 throw-away plug-in. Its command names, tokens and selectors are not the public API.
cmake_minimum_required(VERSION 3.20)
project(VideoProbe LANGUAGES C CXX OBJCXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_OBJCXX_STANDARD 20)
set(SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../4D-Plugin-SDK/4D Plugin API")
set(RES manifest.json)
add_library(VideoProbe MODULE probe.mm "${SDK_DIR}/4DPluginAPI.c" ${RES})
set_source_files_properties("${SDK_DIR}/4DPluginAPI.c" PROPERTIES LANGUAGE CXX
    COMPILE_FLAGS "-Wno-int-conversion -Wno-multichar -Wno-deprecated-declarations")
set_source_files_properties(probe.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
set_source_files_properties(${RES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
set_target_properties(VideoProbe PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION bundle
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
    MACOSX_BUNDLE_GUI_IDENTIFIER com.4d.videoprobe
    MACOSX_BUNDLE_BUNDLE_VERSION 0.0.1 MACOSX_BUNDLE_SHORT_VERSION_STRING 0.0.1
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../probe-test/Plugins")
target_include_directories(VideoProbe PRIVATE "${SDK_DIR}")
target_link_libraries(VideoProbe PRIVATE "-framework AppKit" "-framework AVFoundation" "-framework CoreMedia"
    "-framework QuartzCore" "-framework CoreGraphics")
target_link_options(VideoProbe PRIVATE "LINKER:-exported_symbol,_FourDPackex")
