cmake_minimum_required(VERSION 3.22)

project(MateoVocalProcessor VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    # Static runtime: the plugin works without installing the VC++ redistributable
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE: downloaded automatically (GitHub Actions), or a local copy via -DMVP_LOCAL_JUCE=path
set(MVP_LOCAL_JUCE "" CACHE PATH "Optional path to a local JUCE checkout")
if(MVP_LOCAL_JUCE)
    add_subdirectory(${MVP_LOCAL_JUCE} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MateoVocalProcessor
    COMPANY_NAME                "Mateo"
    COMPANY_WEBSITE             ""
    PRODUCT_NAME                "Mateo Vocal Processor"
    VERSION                     1.0.0
    PLUGIN_MANUFACTURER_CODE    Mteo
    PLUGIN_CODE                 MVoP
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Sampler
    FORMATS                     VST3 Standalone)

set(MVP_SOURCES
    Source/Parameters.cpp
    Source/SampleSource.cpp
    Source/Transforms.cpp
    Source/Engine.cpp
    Source/Presets.cpp
    Source/PluginProcessor.cpp
    Source/MateoLookAndFeel.cpp
    Source/Components.cpp
    Source/Panels.cpp
    Source/PluginEditor.cpp)

target_sources(MateoVocalProcessor PRIVATE ${MVP_SOURCES})

set(MVP_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(MateoVocalProcessor PUBLIC ${MVP_DEFINITIONS})

target_link_libraries(MateoVocalProcessor
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Optional offline test tool (not needed for the plugin build)
option(MVP_BUILD_TESTS "Build the offline render / UI snapshot test tool" OFF)
if(MVP_BUILD_TESTS)
    juce_add_console_app(MVPTests PRODUCT_NAME "MVPTests")
    target_sources(MVPTests PRIVATE ${MVP_SOURCES} Tests/TestMain.cpp)
    target_compile_definitions(MVPTests PRIVATE ${MVP_DEFINITIONS}
        JucePlugin_Name="Mateo Vocal Processor"
        JucePlugin_IsSynth=1
        JucePlugin_WantsMidiInput=1
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0)
    target_link_libraries(MVPTests PRIVATE
        juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
