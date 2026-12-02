cmake_minimum_required(VERSION 3.25)

project(CatastrophyPedals VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Options ------------------------------------------------------------------
option(CP_COPY_PLUGINS "Copy built plugins to the user plugin folders (~/.vst3, ~/.lv2, ~/.clap)" OFF)
option(CP_BUILD_TESTS  "Build the unit tests" ON)

# Identifiers that hosts store in sessions. Changing them after a release breaks
# saved projects, so set the final values before v1.0.
set(CP_LV2_URI  "urn:catastrophy:pedals"  CACHE STRING "LV2 plugin URI")
set(CP_CLAP_ID  "com.catastrophy.pedals"  CACHE STRING "CLAP plugin id (reverse DNS)")

# --- Dependencies (CPM) ---------------------------------------------------------
# Set CPM_SOURCE_CACHE (e.g. ~/.cache/CPM) to share downloads between build dirs.
include(cmake/CPM.cmake)

CPMAddPackage(
    NAME JUCE
    GITHUB_REPOSITORY juce-framework/JUCE
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE)

# JUCE has no native CLAP support; this wraps the JUCE plugin as CLAP.
# Pinned to a main-branch commit: the last tag (0.26.0) is far behind.
CPMAddPackage(
    NAME clap-juce-extensions
    GITHUB_REPOSITORY free-audio/clap-juce-extensions
    GIT_TAG 3837f4a6ed2ab0ba46aba69ae5b7041c7c64ce74)

# --- Core ---------------------------------------------------------------------
# Everything except the plugin entry point and the editor. An INTERFACE library, so
# the plugin and the test binary each compile it with their own copy of JUCE.
add_library(cp_core INTERFACE)

target_sources(cp_core INTERFACE
    src/core/ParamSpec.cpp
    src/core/PedalRegistry.cpp
    src/pedals/builtin/Boost.cpp
    src/pedals/builtin/Delay.cpp
    src/pedals/builtin/Overdrive.cpp
    src/pedals/builtin/RegisterBuiltins.cpp
    src/engine/AudioEngine.cpp
    src/engine/ParameterPool.cpp
    src/engine/SlotInstance.cpp
    src/state/BoardModel.cpp
    src/plugin/PluginProcessor.cpp)

target_include_directories(cp_core INTERFACE src)

target_compile_definitions(cp_core INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    CP_PRODUCT_NAME="Catastrophy Pedals"
    CP_VERSION_STRING="${PROJECT_VERSION}")

target_link_libraries(cp_core INTERFACE
    juce::juce_audio_utils
    juce::juce_dsp)

# --- UI -----------------------------------------------------------------------
# The editor and its components. Separate from cp_core so the engine stays usable
# without it, but linked into the tests too so the editor gets smoke-tested.
add_library(cp_ui INTERFACE)

target_sources(cp_ui INTERFACE
    src/ui/Theme.cpp
    src/ui/ParamControls.cpp
    src/ui/PedalView.cpp
    src/ui/BoardView.cpp
    src/ui/LibraryPanel.cpp
    src/ui/DetailPanel.cpp
    src/ui/TopBar.cpp
    src/plugin/PluginEditor.cpp)

target_link_libraries(cp_ui INTERFACE cp_core)

# --- Plugin ---------------------------------------------------------------------
juce_add_plugin(CatastrophyPedals
    COMPANY_NAME              "Catastrophy"
    PRODUCT_NAME              "Catastrophy Pedals"
    VERSION                   ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE  Ctsp
    PLUGIN_CODE               Cpbd
    FORMATS                   VST3 LV2 Standalone
    LV2URI                    "${CP_LV2_URI}"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES           Fx Distortion Delay
    COPY_PLUGIN_AFTER_BUILD   ${CP_COPY_PLUGINS})

clap_juce_extensions_plugin(
    TARGET        CatastrophyPedals
    CLAP_ID       "${CP_CLAP_ID}"
    CLAP_FEATURES audio-effect distortion delay stereo mono)

target_sources(CatastrophyPedals PRIVATE
    src/plugin/PluginEntry.cpp)

target_compile_definitions(CatastrophyPedals PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CatastrophyPedals
    PRIVATE
        cp_ui
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# --- Tests ----------------------------------------------------------------------
if(CP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
