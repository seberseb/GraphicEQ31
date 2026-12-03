cmake_minimum_required(VERSION 3.22)
project(GraphicEQ31 VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13")
# Runtime estatico en Windows: el plugin no depende de instalar Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(GraphicEQ31
    COMPANY_NAME "MiEstudio"
    PLUGIN_MANUFACTURER_CODE Mies
    PLUGIN_CODE Geq3
    FORMATS VST3 Standalone
    PRODUCT_NAME "Graphic EQ 31"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(GraphicEQ31 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_compile_definitions(GraphicEQ31 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(GraphicEQ31 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
