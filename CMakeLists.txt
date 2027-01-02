cmake_minimum_required(VERSION 3.22)   # JUCE 9.0.7 needs 3.22
project(NeonSynth VERSION 1.18.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# v1.18.3 (#210): Microsoft's C++ runtime (VCRUNTIME140, VCRUNTIME140_1, MSVCP140) is linked into
# the Windows Release binaries. Up to v1.18.2 they needed those DLLs, which Windows does not come
# with and the installer did not bring. The Universal CRT stays a DLL: it is part of Windows 10 and
# 11, and it holds sin, exp and the other maths functions, so the audio comes from the same maths
# code as before and old sessions render bit-identically. /MT asks for the static UCRT (libucrt)
# too, hence the two link options. Debug builds keep the DLLs, which Visual Studio installs. Set
# before any target, JUCE's included, because everything in one binary must use the same runtime.
# tests/windows_imports.py checks the built files.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>")
    add_link_options(
        $<$<NOT:$<CONFIG:Debug>>:/NODEFAULTLIB:libucrt.lib>
        $<$<NOT:$<CONFIG:Debug>>:/DEFAULTLIB:ucrt.lib>)
endif()

# JUCE, the only C++ dependency (FLAC comes inside it). Three ways, first match wins:
#   -DJUCE_DIR=<path>   a JUCE checkout of your own (CI's cached copy, an offline machine);
#   ./JUCE              a checkout inside the project tree;
#   otherwise           CMake downloads it (v1.11.1), pinned to the 9.0.7 release's commit
#                       rather than its tag, so what we build against can never move.
# The JUCE team recommends fetching it from GitHub over package managers; with one dependency
# and no transitive ones, FetchContent needs no extra tool.
set(NEONSYNTH_JUCE_VERSION "9.0.7")

# v1.15.0: the version as a string for the code (the title bar), in every target,
# including the engine library the tests link, which does not get JUCE's JucePlugin_ macros.
add_compile_definitions(NEONSYNTH_VERSION_STRING="${PROJECT_VERSION}")

# The tag or commit the code panel's source links open on GitHub: the version's tag. A private build
# has no tag, so release.yml passes its commit with -DNEONSYNTH_SOURCE_REF=. The default is not cached,
# so that a build folder kept across a version bump follows it.
if(NOT DEFINED NEONSYNTH_SOURCE_REF)
    set(NEONSYNTH_SOURCE_REF "v${PROJECT_VERSION}")
endif()
set_source_files_properties(src/gui/CodePanel.cpp tests/CodePanelTests.cpp PROPERTIES
    COMPILE_DEFINITIONS NEONSYNTH_SOURCE_REF="${NEONSYNTH_SOURCE_REF}")
set(NEONSYNTH_JUCE_COMMIT "ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a")   # tag 9.0.7
if(NOT DEFINED JUCE_DIR AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/JUCE/CMakeLists.txt")
    set(JUCE_DIR "${CMAKE_CURRENT_LIST_DIR}/JUCE")
endif()
if(DEFINED JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    message(STATUS "No JUCE_DIR: fetching JUCE ${NEONSYNTH_JUCE_VERSION} (${NEONSYNTH_JUCE_COMMIT})")
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${NEONSYNTH_JUCE_COMMIT}
        GIT_SHALLOW    FALSE
        GIT_PROGRESS   TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# No fused multiply-add contraction. The grain loop (GrainCloud.h) has scalar, SSE2 and
# AVX2 versions that must render bit-identical audio, so a session sounds the same on
# every machine. A compiler allowed to fuse a*b+c into one FMA (one rounding instead of
# two) does it differently in each version: GCC and Clang do so by default whenever the
# target has FMA (GCC 15 on Ubuntu 26.04 does, out of the box). MSVC doesn't contract
# unless asked (/fp:contract), so it needs no flag.
add_compile_options($<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>:-ffp-contract=off>)

# JUCE's recommended warning flags include -Wfloat-equal. This code compares floats exactly on
# purpose (a parameter still at its default, a value that was just set, a stored flag), so that
# one warning is switched off, which leaves the rest of the warnings readable. This interface
# target must be linked AFTER juce_recommended_warning_flags: CMake puts a dependency's options
# after the target's own, so only a later-linked target can override JUCE's flag. MSVC does not
# have the warning.
add_library(neonsynth_warning_tweaks INTERFACE)
if(NOT MSVC)
    target_compile_options(neonsynth_warning_tweaks INTERFACE -Wno-float-equal)
endif()

# v1.15.0: with the Visual Studio generator (the Windows CI and release builds), `--parallel`
# builds several projects at once but each project's files one by one; /MP compiles a project's
# files in parallel too. Ninja already runs one compiler per file, so this is for the VS
# generator only. It does not touch the warning flags (/WX stays as set below).
if(MSVC AND CMAKE_GENERATOR MATCHES "Visual Studio")
    add_compile_options(/MP)
endif()

# CI turns this on, so a new warning in the project's own code fails the build. It is off by
# default so that a newer compiler cannot stop anyone from building a release locally.
option(NEONSYNTH_WARNINGS_AS_ERRORS "Treat compiler warnings in NeonSynth's own code as errors" OFF)
if(NEONSYNTH_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(neonsynth_warning_tweaks INTERFACE /WX)
    else()
        target_compile_options(neonsynth_warning_tweaks INTERFACE -Werror)
    endif()
endif()

# The integrity job (v1.11.0, .github/workflows/integrity.yml): Clang's warnings for code that is
# never used or never reached, and for every kind of shadowing (the name clash MSVC found in
# v1.10.0 included), which GCC and MSVC do not give. Only NeonSynth's own files get them (the
# .cpp files in src/ and the tests, and through them every header in src/): JUCE's module sources are
# compiled into the same targets and are not written for these warnings, and JUCE's headers
# count as system headers here, so they stay quiet too. With NEONSYNTH_WARNINGS_AS_ERRORS they
# are errors. The source-file properties are set at the end of this file.
option(NEONSYNTH_INTEGRITY "Clang only: extra warnings for unused and unreachable code and shadowing (the integrity job)" OFF)
if(NEONSYNTH_INTEGRITY AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "NEONSYNTH_INTEGRITY needs Clang (configure with -DCMAKE_CXX_COMPILER=clang++)")
endif()
set(neonsynth_integrity_flags
    -Wunreachable-code
    -Wunused-member-function
    -Wunused-private-field
    -Wunused-template
    -Wshadow-all
    --system-header-prefix=juce_)

# Sanitizer build (off by default): AddressSanitizer and UndefinedBehaviorSanitizer for the plugin
# and every test program, so a memory error or undefined behaviour fails the tests instead of going
# unnoticed. UB stops the program (-fno-sanitize-recover) rather than printing a warning ctest would
# ignore. GCC and Clang only (MSVC's /fsanitize=address has no UBSan). Configure it with
# CMAKE_BUILD_TYPE Debug or RelWithDebInfo: a Release plugin build adds link-time optimisation
# (NEONSYNTH_LTO), which makes the reports harder to read and the build much slower. The JUCE code compiled into each target
# is instrumented too, which is what ASan needs to see the buffers JUCE hands to NeonSynth's code.
# Leave NEONSYNTH_WARNINGS_AS_ERRORS off here: GCC 13's shift instrumentation makes it report
# -Wsign-conversion in shifts that are clean in a normal build (CI checks warnings there).
option(NEONSYNTH_SANITIZE "Build NeonSynth and its tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
add_library(neonsynth_sanitize INTERFACE)
if(NEONSYNTH_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "NEONSYNTH_SANITIZE needs GCC or Clang")
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(WARNING "NEONSYNTH_SANITIZE with a Release build also uses LTO; Debug or RelWithDebInfo is recommended")
    endif()
    # Two kinds of check stay recoverable, only so that tests/sanitizer-suppressions.txt can
    # silence them in two JUCE files (UBSan ignores suppressions for unrecoverable checks); the
    # tests run with halt_on_error=1, so they still stop a test anywhere else.
    set(neonsynth_sanitize_flags
        -fsanitize=address,undefined
        -fno-sanitize-recover=undefined
        -fsanitize-recover=nonnull-attribute,shift-base
        -fno-omit-frame-pointer)
    target_compile_options(neonsynth_sanitize INTERFACE ${neonsynth_sanitize_flags})
    target_link_options(neonsynth_sanitize INTERFACE ${neonsynth_sanitize_flags})
endif()

# ThreadSanitizer build (v1.12.0, off by default): the CI job that runs the unit tests with
# -fsanitize=thread, so a data race between the audio thread and the message thread (the
# wavetable hand-off, the scope FIFO, the sample slot) fails the tests. It cannot be combined
# with NEONSYNTH_SANITIZE (ASan and TSan exclude each other). Configure with Debug.
option(NEONSYNTH_TSAN "Build NeonSynth and its tests with ThreadSanitizer (GCC/Clang)" OFF)
if(NEONSYNTH_TSAN)
    if(MSVC OR NEONSYNTH_SANITIZE)
        message(FATAL_ERROR "NEONSYNTH_TSAN needs GCC or Clang, and not NEONSYNTH_SANITIZE")
    endif()
    target_compile_options(neonsynth_sanitize INTERFACE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(neonsynth_sanitize INTERFACE -fsanitize=thread)
endif()

# Code coverage (v1.12.0, off by default): Clang's source-based coverage for the coverage CI job,
# which merges the unit tests' profiles and reports line coverage per file of src/.
option(NEONSYNTH_COVERAGE "Clang only: instrument NeonSynth and its tests for llvm-cov" OFF)
if(NEONSYNTH_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "NEONSYNTH_COVERAGE needs Clang")
    endif()
    target_compile_options(neonsynth_sanitize INTERFACE -fprofile-instr-generate -fcoverage-mapping)
    target_link_options(neonsynth_sanitize INTERFACE -fprofile-instr-generate)
endif()

# Link-time optimisation for the plugin (v1.11.1), Release builds only. The default is ON, so a
# plain configure builds what ships; releases and the CI job that runs the compare test and
# pluginval always use it. For faster local builds, and in the other CI jobs, configure with
# -DNEONSYNTH_LTO=OFF: it is the slowest step of the plugin's build and changes nothing that
# sounds (-ffp-contract=off and no fast-math keep the arithmetic exact either way). The test
# programs never use it. GCC runs its final step on every core (-flto=auto) instead of one, so
# with GCC the flags are set here rather than through JUCE's plain -flto, which would come later
# on the link line and win; MSVC's /LTCG is parallel already.
option(NEONSYNTH_LTO "Link the plugin with link-time optimisation (Release builds)" ON)
add_library(neonsynth_lto INTERFACE)
if(NEONSYNTH_LTO)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(neonsynth_lto INTERFACE $<$<CONFIG:Release>:-flto>)
        target_link_options(neonsynth_lto INTERFACE $<$<CONFIG:Release>:-flto=auto>)
    else()
        target_link_libraries(neonsynth_lto INTERFACE juce::juce_recommended_lto_flags)
    endif()
endif()

# Build speed (after v1.11.1). None of these changes the code the compiler generates, so the
# compare test stays bit-identical; each can be switched off.
#
# NEONSYNTH_PCH: JUCE's module headers are parsed once per target, not once per source file.
# Only NeonSynth's own sources use the precompiled header; JUCE's module sources, which set
# macros before including their headers, are compiled as before. The header holds JUCE's module
# headers only (no "using namespace juce"), so a file sees the same names it did. The test
# programs share one precompiled header (neonsynth_test_pch below).
option(NEONSYNTH_PCH "Precompile JUCE's headers for NeonSynth's own sources" ON)
# C++ only: the project also enables C (JUCE compiles a few C files), which must not get it.
set(neonsynth_pch_headers
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_core/juce_core.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_events/juce_events.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_data_structures/juce_data_structures.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_graphics/juce_graphics.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_gui_basics/juce_gui_basics.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_gui_extra/juce_gui_extra.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_audio_basics/juce_audio_basics.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_audio_formats/juce_audio_formats.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_audio_devices/juce_audio_devices.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_audio_processors/juce_audio_processors.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_audio_utils/juce_audio_utils.h$<ANGLE-R>>"
    "$<$<COMPILE_LANGUAGE:CXX>:<juce_dsp/juce_dsp.h$<ANGLE-R>>")
if(NEONSYNTH_PCH)
    if(DEFINED JUCE_DIR)
        set(neonsynth_juce_source_dir "${JUCE_DIR}")
    else()
        set(neonsynth_juce_source_dir "${juce_SOURCE_DIR}")
    endif()
    file(GLOB neonsynth_juce_module_sources
        "${neonsynth_juce_source_dir}/modules/*/*.cpp" "${neonsynth_juce_source_dir}/modules/*/*.mm")
    set_source_files_properties(${neonsynth_juce_module_sources} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    # ccache can cache files compiled with a precompiled header only if Clang leaves the
    # header's timestamp out (CI sets CCACHE_SLOPPINESS=pch_defines,time_macros too).
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options("SHELL:-Xclang -fno-pch-timestamp")
    endif()
endif()

# NEONSYNTH_FAST_LINKER: on Linux with GCC or Clang, link with mold, or with lld under Clang,
# when installed. Linking the plugin and 24 test programs is most of a rebuild after a small edit.
# mold also links GCC's LTO objects; lld does not, so GCC uses mold or the default linker.
option(NEONSYNTH_FAST_LINKER "Linux, GCC or Clang: link with mold (or lld under Clang) when installed" ON)
if(NEONSYNTH_FAST_LINKER AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    include(CheckLinkerFlag)
    check_linker_flag(CXX "-fuse-ld=mold" NEONSYNTH_HAVE_MOLD)
    if(NEONSYNTH_HAVE_MOLD)
        add_link_options(-fuse-ld=mold)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        check_linker_flag(CXX "-fuse-ld=lld" NEONSYNTH_HAVE_LLD)
        if(NEONSYNTH_HAVE_LLD)
            add_link_options(-fuse-ld=lld)
        endif()
    endif()
endif()

# NEONSYNTH_SPLIT_DWARF: in Debug and RelWithDebInfo builds on Linux, debug information goes to
# .dwo files beside the objects instead of through the linker (the sanitizer and integrity jobs
# build Debug).
option(NEONSYNTH_SPLIT_DWARF "Linux, GCC or Clang: keep debug information out of the link (Debug, RelWithDebInfo)" ON)
if(NEONSYNTH_SPLIT_DWARF AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options($<$<CONFIG:Debug,RelWithDebInfo>:-gsplit-dwarf>)
endif()

juce_add_plugin(NeonSynth
    VERSION                     1.18.3
    COMPANY_NAME                "NeonResearch"
    COMPANY_WEBSITE             "https://github.com/kv244/NeonSynth"   # until a company site is decided (A12)
    BUNDLE_ID                   "com.neonresearch.neonsynth"
    PLUGIN_MANUFACTURER_CODE    AuDs   # from the AudioDSP days; part of the plugin ID, so it stays
    PLUGIN_CODE                 BaSy
    FORMATS                     Standalone VST3
    PRODUCT_NAME                "NeonSynth"
    ICON_BIG                    "${CMAKE_CURRENT_LIST_DIR}/icon.png"
    ICON_SMALL                  "${CMAKE_CURRENT_LIST_DIR}/icon.png"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

juce_generate_juce_header(NeonSynth)

# The CRT theme's fonts (v1.10.0), compiled in so the window looks the same everywhere.
# Both are under the SIL Open Font Licence; fonts/OFL-*.txt ship with the installer.
juce_add_binary_data(NeonSynthFonts
    HEADER_NAME NeonFonts.h
    NAMESPACE NeonFonts
    SOURCES
        fonts/VT323-Regular.ttf
        fonts/IBMPlexMono-Regular.ttf
        fonts/IBMPlexMono-SemiBold.ttf)

# The app's icon, drawn beside the name in the editor's header (v1.18.3), and Lattice.cpp's data.
juce_add_binary_data(NeonSynthImages
    HEADER_NAME NeonImages.h
    NAMESPACE NeonImages
    SOURCES
        icon.png
        src/gui/Lattice.dat)

# The source files the code panel scrolls through (v1.18.3), compiled in as text: every file that
# CodePanelEntries.h names, so a new // @code marker brings its file along.
set(neonsynth_panel_entries ${CMAKE_CURRENT_LIST_DIR}/src/gui/CodePanelEntries.h)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${neonsynth_panel_entries})
file(READ ${neonsynth_panel_entries} neonsynth_panel_text)
string(REGEX MATCHALL "{ \"src/[A-Za-z0-9_/]+[.](h|cpp)\"" neonsynth_panel_files "${neonsynth_panel_text}")
list(TRANSFORM neonsynth_panel_files REPLACE "{ \"|\"" "")
list(REMOVE_DUPLICATES neonsynth_panel_files)
juce_add_binary_data(NeonSynthPanelSources
    HEADER_NAME NeonPanelSources.h
    NAMESPACE NeonPanelSources
    SOURCES ${neonsynth_panel_files})

# Every .cpp file of the plugin, in one list: the plugin, the tests' engine library and the
# integrity build all compile the same files (v1.13.0, when message-thread code left the headers).
set(neonsynth_cpp_sources
    src/state/SessionState.cpp
    src/state/PresetManager.cpp
    src/state/AbSnapshots.cpp
    src/state/Favourites.cpp
    src/state/UpdateCheck.cpp
    src/state/TakeFiles.cpp
    src/sequencer/StepSequencer.cpp
    src/gui/NeonSynthEditor.cpp
    src/gui/NeonSynthEditorLayout.cpp
    src/gui/NeonSynthEditorEvents.cpp
    src/gui/CrtLookAndFeel.cpp
    src/gui/SpectrumView.cpp
    src/gui/HarmonicsView.cpp
    src/gui/ShapeView.cpp
    src/gui/SlowScope.cpp
    src/gui/SequencerView.cpp
    src/gui/StepChance.cpp
    src/gui/AdsrView.cpp
    src/gui/PatternRow.cpp
    src/gui/StepKeys.cpp
    src/gui/PresetBar.cpp
    src/gui/AbCompare.cpp
    src/gui/SampleView.cpp
    src/gui/PageBar.cpp
    src/gui/PlayPage.cpp
    src/gui/FeedbackPage.cpp
    src/gui/FeedbackLfoTag.cpp
    src/gui/LoopView.cpp
    src/gui/FxPage.cpp
    src/gui/FxViews.cpp
    src/gui/GrainPage.cpp
    src/gui/GrainView.cpp
    src/gui/PitchEnvView.cpp
    src/gui/TouchControls.cpp
    src/gui/ChordReadout.cpp
    src/gui/HarmonyText.cpp
    src/gui/ScaleFinder.cpp
    src/gui/MidiLearnOverlay.cpp
    src/gui/UpdateNotice.cpp
    src/gui/RecordStrip.cpp
    src/gui/TakeDialog.cpp
    src/gui/RecordControls.cpp
    src/gui/CodePanelText.cpp
    src/gui/CodePanel.cpp
    src/gui/Visualizer.cpp
    src/gui/VisualizerFeed.cpp
    src/gui/VisualizerCanvas.cpp
    src/gui/VisualizerWindow.cpp
    src/gui/LandscapeScene.cpp
    src/gui/LandscapeGl.cpp
    src/gui/Lattice.cpp
    src/plugin/NeonSynthProcessor.cpp
    src/plugin/Parameters.cpp
    src/plugin/MidiRouter.cpp
    src/plugin/MidiLearn.cpp
    src/plugin/NeonSynthVoice.cpp
    src/plugin/MidiLogger.cpp
    src/plugin/Recorder.cpp)

target_sources(NeonSynth
    PRIVATE
        # src/dsp
        src/dsp/Oscillator.h
        src/dsp/Blep4.h
        src/dsp/Chop.h
        src/dsp/ChopSettings.h
        src/dsp/SampleReader.h
        src/dsp/GrainCloud.h
        src/dsp/GrainMovement.h
        src/dsp/StereoCloud.h
        src/dsp/CytomicSvf.h
        src/dsp/VoiceEnvelope.h
        src/dsp/Lfo.h
        src/dsp/Modulation.h
        src/dsp/Sculpt.h
        src/dsp/Feedback.h
        src/dsp/Wavetable.h
        src/dsp/RingFm.h
        src/dsp/Volterra.h
        src/dsp/CycleAnalysis.h
        src/dsp/PitchEnvelope.h
        src/dsp/Chorus.h
        src/dsp/Echo.h
        src/dsp/Reverb.h
        # src/sequencer
        src/sequencer/Arpeggiator.h
        src/sequencer/StepSequencer.h
        src/sequencer/StepSequencer.cpp
        # src/state
        src/state/SampleData.h
        src/state/SampleLoader.h
        src/state/SampleSlot.h
        src/state/PresetManager.h
        src/state/PresetManager.cpp
        src/state/AbSnapshots.h
        src/state/AbSnapshots.cpp
        src/state/Favourites.h
        src/state/Favourites.cpp
        src/state/UpdateCheck.h
        src/state/UpdateCheck.cpp
        src/state/TakeFiles.h
        src/state/TakeFiles.cpp
        src/state/FactoryPresets.h
        src/state/SessionState.h
        src/state/FourierState.h
        src/state/StateFormat.h
        src/state/SessionState.cpp
        # src/gui
        src/gui/NeonSynthEditor.h
        src/gui/NeonSynthEditor.cpp
        src/gui/NeonSynthEditorLayout.cpp
        src/gui/NeonSynthEditorEvents.cpp
        src/gui/CrtTheme.h
        src/gui/CrtFrame.h
        src/gui/CrtLookAndFeel.h
        src/gui/CrtLookAndFeel.cpp
        src/gui/NeonStyle.h
        src/gui/SignalHistory.h
        src/gui/ScopeView.h
        src/gui/SpectrumView.h
        src/gui/SpectrumView.cpp
        src/gui/LevelMeter.h
        src/gui/AdsrView.h
        src/gui/AdsrView.cpp
        src/gui/VoiceLights.h
        src/gui/SampleView.h
        src/gui/SampleView.cpp
        src/gui/ShapeView.h
        src/gui/ShapeView.cpp
        src/gui/SlowScope.h
        src/gui/SlowScope.cpp
        src/gui/SlowScopeModel.h
        src/gui/HarmonicsView.h
        src/gui/HarmonicsView.cpp
        src/gui/LfoView.h
        src/gui/SequencerView.h
        src/gui/SequencerView.cpp
        src/gui/StepChance.h
        src/gui/StepChance.cpp
        src/gui/PatternRow.h
        src/gui/PatternRow.cpp
        src/gui/StepKeys.h
        src/gui/StepKeys.cpp
        src/gui/PresetBar.h
        src/gui/PresetBar.cpp
        src/gui/AbCompare.h
        src/gui/AbCompare.cpp
        src/gui/Page.h
        src/gui/PageBar.h
        src/gui/PageBar.cpp
        src/gui/PlayPage.h
        src/gui/PlayPage.cpp
        src/gui/FeedbackPage.h
        src/gui/FeedbackPage.cpp
        src/gui/FeedbackLfoTag.h
        src/gui/FeedbackLfoTag.cpp
        src/gui/LoopView.h
        src/gui/LoopView.cpp
        src/gui/FxPage.h
        src/gui/FxPage.cpp
        src/gui/FxViews.h
        src/gui/FxViews.cpp
        src/gui/GrainPage.h
        src/gui/GrainPage.cpp
        src/gui/GrainView.h
        src/gui/GrainView.cpp
        src/gui/PitchEnvView.h
        src/gui/PitchEnvView.cpp
        src/gui/TouchControls.h
        src/gui/TouchControls.cpp
        src/gui/ArpControls.h
        src/gui/ChordBox.h
        src/gui/ChordReadout.h
        src/gui/ChordReadout.cpp
        src/gui/HarmonyText.h
        src/gui/HarmonyText.cpp
        src/gui/ScaleFinder.h
        src/gui/ScaleFinder.cpp
        src/gui/MidiLearnOverlay.h
        src/gui/MidiLearnOverlay.cpp
        src/gui/UpdateNotice.h
        src/gui/UpdateNotice.cpp
        src/gui/RecordStrip.h
        src/gui/RecordStrip.cpp
        src/gui/TakeDialog.h
        src/gui/TakeDialog.cpp
        src/gui/RecordControls.h
        src/gui/RecordControls.cpp
        src/gui/CodePanel.h
        src/gui/CodePanel.cpp
        src/gui/CodePanelText.h
        src/gui/CodePanelText.cpp
        src/gui/CodePanelEntries.h
        src/gui/Visualizer.h
        src/gui/Visualizer.cpp
        src/gui/VisualizerFeed.h
        src/gui/VisualizerFeed.cpp
        src/gui/VisualizerCanvas.h
        src/gui/VisualizerCanvas.cpp
        src/gui/VisualizerWindow.h
        src/gui/VisualizerWindow.cpp
        src/gui/LandscapeScene.h
        src/gui/LandscapeScene.cpp
        src/gui/LandscapeGl.h
        src/gui/LandscapeGl.cpp
        src/gui/VisualizerScene.h
        src/gui/Lattice.h
        src/gui/Lattice.cpp
        # src/plugin
        src/plugin/NeonSynthProcessor.h
        src/plugin/NeonSynthProcessor.cpp
        src/plugin/Parameters.h
        src/plugin/Parameters.cpp
        src/plugin/ArpSource.h
        src/plugin/MidiRouter.h
        src/plugin/MidiRouter.cpp
        src/plugin/MidiLearn.h
        src/plugin/MidiLearn.cpp
        src/plugin/Chord.h
        src/plugin/Harmony.h
        src/plugin/PlayingSynthesiser.h
        src/plugin/VoiceAllocator.h
        src/plugin/NeonSynthVoice.h
        src/plugin/VoiceInfo.h
        src/plugin/VoiceParams.h
        src/plugin/NeonSynthVoice.cpp
        src/plugin/MidiLogger.h
        src/plugin/MidiLogger.cpp
        src/plugin/Recorder.h
        src/plugin/Recorder.cpp
)

target_compile_definitions(NeonSynth
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0   # never shipped as VST2; parameters use ParameterID
        JUCE_WEB_BROWSER=0   # plugin has no embedded browser
        JUCE_USE_CURL=0      # no curl: only the Standalone's update check (v1.18.2) goes online, through
                             # WinINet on Windows and NSURLSession on macOS; on Linux it fails silently
)

target_link_libraries(NeonSynth
    PRIVATE
        NeonSynthFonts
        NeonSynthImages
        NeonSynthPanelSources
        juce::juce_core
        juce::juce_gui_basics
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_plugin_client
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_opengl   # v1.18.4: the Standalone's visualizer (gui/VisualizerWindow.h)
    PUBLIC
        juce::juce_recommended_config_flags
        neonsynth_lto
        juce::juce_recommended_warning_flags
        neonsynth_warning_tweaks
        neonsynth_sanitize
)

# Sources are grouped by job (v1.11.0): src/dsp (signal processing), src/sequencer,
# src/state (samples and their hand-off), src/gui (the editor and its views) and src/plugin
# (processor, parameters, MIDI router, voice and its allocator, MIDI log; src/state also holds the
# session's save and load since v1.11.1). Includes name the folder: #include "dsp/Oscillator.h".
target_include_directories(NeonSynth
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/src
)
if(NEONSYNTH_PCH)
    target_precompile_headers(NeonSynth PRIVATE ${neonsynth_pch_headers})
endif()

# ---------------------------------------------------------------------------
# Optional tests, one executable per file in tests/ (listed in NEONSYNTH_UNIT_TESTS or
# NEONSYNTH_ENGINE_TESTS below). JUCE and the engine are compiled once for all of them (v1.11.1),
# so each new test costs only its own file:
#   cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
#   cmake --build build --config Release --target unit_tests
#   ctest --test-dir build -C Release --output-on-failure
# Each executable exits non-zero if any test fails. A new test only needs its name added to one
# of the two lists; CI runs everything ctest knows about.
# ---------------------------------------------------------------------------
option(NEONSYNTH_BUILD_TESTS "Build the unit tests and the render benchmark" OFF)

if(NEONSYNTH_BUILD_TESTS)
    enable_testing()
    add_custom_target(unit_tests)

    # v1.11.1: JUCE and the engine are each compiled once for all the test programs, as two
    # static libraries they link, instead of once per program (before: every one of the 23
    # programs compiled the JUCE modules it used, and 12 of them NeonSynthProcessor.cpp too).
    #
    #   neonsynth_test_juce   the JUCE modules the tests use, built as a console application
    #                         would build them; its JuceHeader.h is written below
    #   neonsynth_engine      the processor and everything it includes (voice, DSP, sequencer,
    #                         state, and the editor for EditorTests), plus the fonts
    #
    # The plugin keeps its own copy of both: its JUCE is configured as a plugin
    # (JucePlugin_* definitions, the wrappers), which a test program must not be.
    add_library(neonsynth_test_juce STATIC)
    target_link_libraries(neonsynth_test_juce
        PRIVATE
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_audio_formats
            juce::juce_dsp
            juce::juce_opengl
        PUBLIC
            juce::juce_recommended_config_flags
            neonsynth_sanitize)
    target_compile_definitions(neonsynth_test_juce
        PUBLIC
            JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
            JUCE_STANDALONE_APPLICATION=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_MODAL_LOOPS_PERMITTED=1)          # EditorTests runs the message loop
    # The modules' include paths and JUCE_MODULE_AVAILABLE_* definitions reach the programs
    # that link this library (JUCE's modules are linked privately, so their sources compile
    # here once and nowhere else).
    target_include_directories(neonsynth_test_juce INTERFACE
        $<TARGET_PROPERTY:neonsynth_test_juce,INCLUDE_DIRECTORIES>
        ${CMAKE_CURRENT_BINARY_DIR}/neonsynth_test_juce)
    target_compile_definitions(neonsynth_test_juce INTERFACE
        $<TARGET_PROPERTY:neonsynth_test_juce,COMPILE_DEFINITIONS>)
    set_target_properties(neonsynth_test_juce PROPERTIES POSITION_INDEPENDENT_CODE ON)
    # JuceHeader.h for the tests and the engine, as juceaide would write it for a target with
    # these modules (juce_generate_juce_header only works on juce_add_* targets).
    # file(CONFIGURE) writes it only when its text changes, so a re-configure doesn't rebuild every
    # file that includes it.
    file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/neonsynth_test_juce/JuceHeader.h CONTENT
"#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_events/juce_events.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_opengl/juce_opengl.h>
#if ! DONT_SET_USING_JUCE_NAMESPACE
 using namespace juce;
#endif
")

    add_library(neonsynth_engine STATIC ${neonsynth_cpp_sources})
    target_include_directories(neonsynth_engine PUBLIC ${CMAKE_CURRENT_LIST_DIR}/src)
    target_link_libraries(neonsynth_engine
        PUBLIC
            neonsynth_test_juce
            NeonSynthFonts
            NeonSynthImages
            NeonSynthPanelSources
        PRIVATE
            juce::juce_recommended_warning_flags
            neonsynth_warning_tweaks)
    set_target_properties(neonsynth_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(NEONSYNTH_PCH)
        target_precompile_headers(neonsynth_engine PRIVATE ${neonsynth_pch_headers})
    endif()

    # Unit tests of single classes: one program per file, linking only JUCE.
    set(NEONSYNTH_UNIT_TESTS StepSequencerTests VoiceEnvelopeTests OscillatorTests ChopTests SculptTests SampleDataTests SampleReaderTests GranularTests FilterTests LfoTests ModulationTests CycleAnalysisTests
        MidiLoggerTests)   # v1.15.0: the MIDI logger alone (plugin/MidiLogger.h, .cpp)

    # Programs that drive the whole processor directly (no host, no Python), linking the engine:
    #   RenderBenchmark       times processBlock for a few load scenarios (not run by ctest)
    #   UiFilm                v1.18.3: films the window while a timeline plays (docs/demo/teaser.py; not a test, built only when named)
    #   RealtimeSafetyTests   fails if processBlock allocates
    #   ParameterLayoutTests  fails if a parameter changed other than by being appended
    #   SessionStateTests     saving and restoring the sample with a session
    #   StateFuzzTests        damaged and hostile sessions must not crash or break the processor
    #   EditorTests           drives the editor offscreen with mouse events: every parameter's control,
    #                         the sources' controls, knobs, boxes, buttons, the voice lights, OUTPUT and
    #                         MODULATION (on Linux the editor tests need an X display, e.g. xvfb-run)
    #   EditorViewTests       v1.14.0, split from EditorTests: the step grid, the CHOP strip, the sample view,
    #                         sample loading, the envelope view and its tabs
    #   EditorLookTests       v1.14.0, split from EditorTests: view buttons and the ? button, SCANLINES, the CRT look,
    #                         every view painting at every size, what is kept with the state
    #   HarmonicsViewTests    v1.14.0, split from EditorTests: HARMONICS, the aliasing marks, DRAW
    #   PitchTests, MidiModulationTests, PlayingTests, PresetTests, VoiceStealingTests, SweepTests
    #   RouterTests           the MIDI router alone (HOLD, the ENTER queue, the step keys' queue, the internal clock)
    #   RingFmTests           v1.13.0: the ring modulator and FM, alone and through the processor
    #   VolterraTests         v1.13.0: CHARACTER (dsp/Volterra.h): its sum, harmonics, aliasing, latency, MIX 0 = v1.12
    #   PageTests             v1.14.0: the page tabs, Ctrl+1 / Ctrl+2, the page kept with the session, PLAY's
    #                         v1.13 bounds, the header's order at 75%, 100% and 150% (an X display on Linux)
    #   ScreenshotTests       v1.14.0: the editor rendered offscreen, each page compared with tests/screenshots/*.png
    #                         (--write regenerates them; an X display on Linux, like EditorTests)
    #   FeedbackTests         v1.14.0: the feedback stage (dsp/Feedback.h): routes at 0 = v1.13, finite, no DC, level, tuning, clicks
    #   ChorusTests           v1.15.0: the chorus (dsp/Chorus.h): MIX 0 = v1.14, delay, level, width, clicks, every rate
    #   EchoTests             v1.15.0: the echo (dsp/Echo.h): MIX 0 skips it, timing, ping-pong, decay, tail, clicks, reset
    #   PitchEnvelopeTests    v1.15.0: the pitch envelope (dsp/PitchEnvelope.h): its curve, pitch on every source, legato, clicks
    #   ReverbTests           v1.15.1: the reverb (dsp/Reverb.h): MIX 0 skips it, decay (T60), damping, tail, stability, stereo, clicks, reset
    #   VelocityTests         v1.16.1: VEL -> AMP, and velocity's FM, fold, pitch and feedback routes (applyVelocity): 0 = v1.15, extremes finite
    #   StepKeysTests         v1.16.1: the computer keyboard's step keys through the editor and the synth (an X display on Linux)
    #   AftertouchTests       v1.16.2: AT -> CUTOFF, AMP, VIBRATO through the processor: 0 = v1.16.1, the swell, poly AT per key
    #   ArpTests              v1.18.3: the arpeggiator's orders, octaves and pool (sequencer/Arpeggiator.h), and the router playing it: clocks, HOLD, CHORD, block sizes, stuck notes
    #   ChordTests            v1.16.2: CHORD's types and Diatonic (plugin/Chord.h), and the router's chord path; v1.18.2 Harmony, FIND, scale-only chords
    #   MidiLearnTests        v1.16.2: learning, absolute and relative controllers, the state, the MiniLab 3 map
    #   GrainMovementTests    v1.16.5: SIZE / PAN SPREAD, FREEZE, the stereo cloud and its telemetry through the processor
    #   GrainPageTests        v1.16.5: the GRAIN page's controls, readouts and head (an X display on Linux)
    #   FavouritesTests       v1.17.2: the favourites file (state/Favourites.h): toggling, sharing, damaged files, stepping
    #   HeardCycleTests       v1.17.3: the SHAPE strip's HEARD tap (plugin/HeardCycle.h): bins, true scale, audio unchanged
    #   UpdateCheckTests      v1.18.2: the Standalone's update check with saved replies (never online), its settings
    #                         file, the notice, and that a plug-in never checks (an X display on Linux)
    #   CodePanelTests        v1.18.0: the live code panel's table (every parameter, lines as in the source), values, wrapping, links
    #   AbCompareTests        v1.18.2: A/B compare (state/AbSnapshots.h, gui/AbCompare.h): the snapshots, the loudness
    #                         match, nothing in the session, the header control (an X display on Linux)
    #   RecorderTests         v1.18.2: Record what you play (plugin/Recorder.h, state/TakeFiles.h): the take starts at
    #                         the first note or the sequencer's start, the 1:00 limit, the tail, output unchanged, the WAV bit-exact
    #   TakeDialogTests       v1.18.2: the ? menu's Record entry, the strip over the logo and the Save dialog's states
    #                         (Standalone editor; an X display on Linux)
    #   SlowScopeTests        v1.18.2: SLOW, the scope's slow motion (gui/SlowScopeModel.h, gui/SlowScope.h): sweeps, STEP,
    #                         PIN, the view setting, the tap's two wishes, one read for SHAPE and SLOW, audio unchanged, layout
    #   TooltipTests          v1.18.3: every control and view has a mouse-over hint (the window scanned point by point),
    #                         and the hints' look: bright green, left-aligned (an X display on Linux)
    #   ArpGuiTests           v1.18.3: ARP in the window: the two menus, what it dims, the header line, the step grid's
    #                         cells, ENTER's pause (an X display on Linux)
    #   VisualizerTests       v1.18.4: the Standalone's visualizer: only there, the menu, its feed, the scene and its flash
    #                         limit, the window's place, full screen, audio unchanged (an X display on Linux)
    #   LatticeTests          v1.18.4: gui/Lattice.h's window, in the Standalone only
    set(NEONSYNTH_ENGINE_TESTS RealtimeSafetyTests ParameterLayoutTests SessionStateTests StateFuzzTests EditorTests PitchTests MidiModulationTests
        PlayingTests PresetTests VoiceStealingTests SweepTests RouterTests FourierTests FourierDspTests RingFmTests VolterraTests
        ScreenshotTests PageTests EditorViewTests EditorLookTests HarmonicsViewTests FeedbackTests ChorusTests EchoTests PitchEnvelopeTests ReverbTests
        VelocityTests StepKeysTests AftertouchTests ChordTests ArpTests MidiLearnTests GrainMovementTests GrainPageTests
        FavouritesTests HeardCycleTests UpdateCheckTests CodePanelTests AbCompareTests RecorderTests TakeDialogTests
        SlowScopeTests TooltipTests ArpGuiTests VisualizerTests LatticeTests)
    if(NEONSYNTH_TSAN)
        # RealtimeSafetyTests replaces operator new to catch allocations, and so does TSan's
        # runtime: the two cannot be linked together. The other jobs run it.
        list(REMOVE_ITEM NEONSYNTH_ENGINE_TESTS RealtimeSafetyTests)
    endif()

    foreach(program ${NEONSYNTH_UNIT_TESTS} ${NEONSYNTH_ENGINE_TESTS} RenderBenchmark UiFilm)
        add_executable(${program} tests/${program}.cpp)
        target_include_directories(${program} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)
        target_compile_definitions(${program} PRIVATE
            NEONSYNTH_TESTS_DIR="${CMAKE_CURRENT_LIST_DIR}/tests")   # fixtures, the parameter layout
        target_link_libraries(${program} PRIVATE
            juce::juce_recommended_warning_flags
            neonsynth_warning_tweaks)
        # Kept where they were before v1.11.1, so the test programs land in the same place.
        set_target_properties(${program} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${program}_artefacts/$<CONFIG>)
        # The processor is about 400 KB, and several test programs keep two or three on the stack:
        # more than Windows' default 1 MB stack (a stack overflow on MSVC, v1.18.2). 16 MB, as Linux allows.
        if(MSVC)
            target_link_options(${program} PRIVATE /STACK:16777216)
        endif()
    endforeach()

    set_target_properties(UiFilm PROPERTIES EXCLUDE_FROM_ALL TRUE)

    foreach(test ${NEONSYNTH_UNIT_TESTS})
        target_link_libraries(${test} PRIVATE neonsynth_test_juce)
    endforeach()
    # Unit tests whose class has a .cpp of its own (v1.13.0) compile it in, still without the engine.
    target_sources(StepSequencerTests PRIVATE src/sequencer/StepSequencer.cpp tests/StepProbabilityTests.cpp)   # v1.16.5: probability, its own file
    target_sources(EditorTests PRIVATE tests/EditorMovementTests.cpp)   # v1.16.5: step probability and LFO FEEDBACK, its own file
    target_sources(ArpTests PRIVATE tests/ArpRuleTests.cpp)   # v1.18.3: the arpeggiator's rules alone, their own file
    target_sources(PresetTests PRIVATE tests/PresetBarTests.cpp)   # v1.17.1: the preset bar and its windows, its own file
    target_sources(MidiLoggerTests PRIVATE src/plugin/MidiLogger.cpp)

    # One precompiled header for all the test programs, built by this small target with the
    # same flags they use (a precompiled header only fits a compile with matching flags).
    if(NEONSYNTH_PCH)
        file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/neonsynth_test_pch.cpp CONTENT "// precompiled header owner\n")
        add_library(neonsynth_test_pch OBJECT ${CMAKE_CURRENT_BINARY_DIR}/neonsynth_test_pch.cpp)
        target_compile_definitions(neonsynth_test_pch PRIVATE
            NEONSYNTH_TESTS_DIR="${CMAKE_CURRENT_LIST_DIR}/tests")
        target_link_libraries(neonsynth_test_pch PRIVATE
            neonsynth_test_juce
            juce::juce_recommended_warning_flags
            neonsynth_warning_tweaks)
        target_precompile_headers(neonsynth_test_pch PRIVATE ${neonsynth_pch_headers})
        foreach(program ${NEONSYNTH_UNIT_TESTS} ${NEONSYNTH_ENGINE_TESTS} RenderBenchmark UiFilm)
            target_precompile_headers(${program} REUSE_FROM neonsynth_test_pch)
        endforeach()
    endif()
    foreach(program ${NEONSYNTH_ENGINE_TESTS} RenderBenchmark UiFilm)
        target_link_libraries(${program} PRIVATE neonsynth_engine)
    endforeach()

    foreach(program ${NEONSYNTH_UNIT_TESTS} ${NEONSYNTH_ENGINE_TESTS})
        add_dependencies(unit_tests ${program})
        add_test(NAME ${program} COMMAND ${program})
        if(program STREQUAL "ScreenshotTests")
            set_tests_properties(${program} PROPERTIES SKIP_RETURN_CODE 77)   # skipped off Linux: its references are Linux renders
        endif()
    endforeach()

    if(NEONSYNTH_SANITIZE)
        # The sanitizers' run-time options, for every test ctest runs (see NEONSYNTH_SANITIZE).
        # LeakSanitizer stays on (the default): no test leaks today, JUCE's singletons and the
        # GUI tests' system libraries included. Use-after-return and initialisation-order checks
        # are added, and UBSan halts on the checks left recoverable, except where the
        # suppressions file says otherwise.
        get_property(neonsynth_all_tests DIRECTORY PROPERTY TESTS)
        set_tests_properties(${neonsynth_all_tests} PROPERTIES ENVIRONMENT
            "ASAN_OPTIONS=strict_string_checks=1:detect_stack_use_after_return=1:check_initialization_order=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1:suppressions=${CMAKE_CURRENT_LIST_DIR}/tests/sanitizer-suppressions.txt")
    endif()
    if(NEONSYNTH_TSAN)
        get_property(neonsynth_all_tests DIRECTORY PROPERTY TESTS)
        set_tests_properties(${neonsynth_all_tests} PROPERTIES ENVIRONMENT
            "TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1:suppressions=${CMAKE_CURRENT_LIST_DIR}/tests/tsan-suppressions.txt")
    endif()
endif()

if(NEONSYNTH_INTEGRITY)
    file(GLOB neonsynth_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/tests/*.cpp)
    set_source_files_properties(${neonsynth_cpp_sources} ${neonsynth_test_sources}
        PROPERTIES COMPILE_OPTIONS "${neonsynth_integrity_flags}")
endif()
