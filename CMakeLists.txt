# =====================================================================
#  SHEFFIELD 4X4  -  UK bassline synthesizer (VST3)
#  This file tells the free build tool "CMake" how to build the plugin.
#  CMake will automatically download the free JUCE framework for you.
# =====================================================================
cmake_minimum_required(VERSION 3.22)

# Link the Visual C++ runtime INTO the plugin, so nobody needs to install
# extra Microsoft downloads for it to work on another PC.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Sheffield4x4 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Download JUCE (free audio plugin framework) --------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.9
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ---- Describe the plugin --------------------------------------------
juce_add_plugin(Sheffield4x4
    COMPANY_NAME               "Sheffield Sound"
    PRODUCT_NAME               "SHEFFIELD 4X4"
    PLUGIN_MANUFACTURER_CODE   Shef
    PLUGIN_CODE                Sh4x
    IS_SYNTH                   TRUE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD    FALSE      # we copy it ourselves (needs admin rights)
    FORMATS                    VST3 Standalone
    VST3_CATEGORIES            Instrument Synth
)

# ---- Source files ----------------------------------------------------
target_sources(Sheffield4x4 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Parameters.h
    Source/Synth.h
    Source/Presets.h
    Source/LookAndFeel.h
)

target_include_directories(Sheffield4x4 PRIVATE Source)

target_compile_definitions(Sheffield4x4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Sheffield4x4
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
