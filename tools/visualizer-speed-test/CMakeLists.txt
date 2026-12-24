# Speed test for the visualizer (roadmap v1.18.4). Stands alone: not part of the NeonSynth build.
#   cmake -S tools/visualizer-speed-test -B build-speed [-DJUCE_DIR=<path>]
cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # one .exe, nothing else to install
project(NeonSynthSpeedTest VERSION 1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                              GIT_TAG ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a)   # 9.0.7, as the plug-in
    FetchContent_MakeAvailable(JUCE)
endif()

set(SAMPLES "${CMAKE_CURRENT_LIST_DIR}/../../demos/samples")
juce_add_gui_app(SpeedTest PRODUCT_NAME "NeonSynth-SpeedTest2" COMPANY_NAME "NeonResearch")
juce_generate_juce_header(SpeedTest)
juce_add_binary_data(SpeedTestSounds SOURCES
    "${SAMPLES}/126-probability-acid-storm-C4.flac" "${SAMPLES}/133-pressure-beast-C4.flac")
target_sources(SpeedTest PRIVATE Main.cpp)
target_compile_definitions(SpeedTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(SpeedTest PRIVATE SpeedTestSounds juce::juce_gui_basics juce::juce_opengl juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(UNIX AND NOT APPLE)   # only for checking the test itself
    target_link_libraries(SpeedTest PRIVATE EGL GL)
endif()
