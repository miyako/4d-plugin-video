# Gate 0 throw-away plug-in. Its command names, tokens and selectors are not the public API.
cmake_minimum_required(VERSION 3.20)
project(VideoProbe LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
if(WIN32)  # only the window capture, straight into the product's test project
  set(API "${CMAKE_CURRENT_SOURCE_DIR}/../../4D-Plugin-SDK/4D Plugin API")
  set(OUT "${CMAKE_CURRENT_SOURCE_DIR}/../../Video/Video-test/Plugins/VideoProbe.bundle/Contents/Windows64")
  add_library(VideoProbe SHARED probe_win.cpp "${API}/4DPluginAPI.c")
  set_source_files_properties("${API}/4DPluginAPI.c" PROPERTIES LANGUAGE CXX)
  target_compile_definitions(VideoProbe PRIVATE _WIN32_WINNT=0x0A00 WINVER=0x0A00 NOMINMAX)
  target_include_directories(VideoProbe PRIVATE "${API}")
  target_link_libraries(VideoProbe PRIVATE user32 gdi32 ole32 windowscodecs)
  set_target_properties(VideoProbe PROPERTIES SUFFIX ".4DX" LINK_FLAGS "/DEF:\"${API}/4DPluginAPI.def\"" MSVC_RUNTIME_LIBRARY MultiThreaded
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUT}" RUNTIME_OUTPUT_DIRECTORY_DEBUG "${OUT}")
  add_custom_command(TARGET VideoProbe POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory "${OUT}/../Resources"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" "${OUT}/../Resources")
  return()
endif()
enable_language(OBJCXX)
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
