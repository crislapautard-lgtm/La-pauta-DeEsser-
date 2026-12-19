cmake_minimum_required(VERSION 3.22)
project(LaPautaDeEsser VERSION 1.0.0 LANGUAGES CXX)

# JUCE can configure C dependencies even though the plugin sources are C++.
# Keep C compilation rules explicit for reproducible Linux builds.
set(CMAKE_C_COMPILE_OBJECT
    "<CMAKE_C_COMPILER> <DEFINES> <INCLUDES> <FLAGS> -o <OBJECT> -c <SOURCE>")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LaPautaDeEsser
    COMPANY_NAME "La Pauta"
    BUNDLE_ID "com.lapauta.deesser"
    PLUGIN_MANUFACTURER_CODE LpRD
    PLUGIN_CODE D3ss
    FORMATS VST3
    PRODUCT_NAME "La Pauta DeEsser"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# JUCE 8 requires this explicit helper to generate JuceHeader.h
# and add the generated-header directory to the plugin target.
juce_generate_juce_header(LaPautaDeEsser)

target_sources(LaPautaDeEsser PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/LaPautaLookAndFeel.cpp
    Source/FactoryPresets.cpp
)

target_compile_definitions(LaPautaDeEsser PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LaPautaDeEsser PRIVATE
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(LaPautaDeEsser PRIVATE /O2 /permissive- /EHsc)
endif()

# Herramienta opcional (solo CI / desarrollo): renderiza la interfaz real a PNG.
option(LAPAUTA_BUILD_SNAPSHOT "Build UI snapshot tool" OFF)
if(LAPAUTA_BUILD_SNAPSHOT)
    juce_add_console_app(LaPautaSnapshot PRODUCT_NAME "LaPautaSnapshot")
    juce_generate_juce_header(LaPautaSnapshot)
    target_sources(LaPautaSnapshot PRIVATE
        tests/ui_snapshot.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/LaPautaLookAndFeel.cpp
        Source/FactoryPresets.cpp)
    target_include_directories(LaPautaSnapshot PRIVATE Source)
    target_compile_definitions(LaPautaSnapshot PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="La Pauta DeEsser")
    target_link_libraries(LaPautaSnapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
