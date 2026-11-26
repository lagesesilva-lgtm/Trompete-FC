cmake_minimum_required(VERSION 3.22)
project(TrompeteFX VERSION 1.1.0)

# JUCE: usa uma copia local se TFX_JUCE_DIR for informado, senao baixa do GitHub
if(TFX_JUCE_DIR)
    add_subdirectory(${TFX_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(TFX_FORMATS AUv3 Standalone)
else()
    set(TFX_FORMATS VST3 Standalone)
endif()

juce_add_plugin(TrompeteFX
    COMPANY_NAME "TrompeteFX"
    PRODUCT_NAME "Trompete FX"
    BUNDLE_ID "com.trompetefx.pedal"
    PLUGIN_MANUFACTURER_CODE Tfxp
    PLUGIN_CODE Tfx1
    FORMATS ${TFX_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    VST3_CATEGORIES Fx Pitch\ Shift
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "O Trompete FX usa a entrada de audio para processar o trompete ou a voz."
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "O Bluetooth e usado para conectar o controlador MIDI (Chocolate)."
    BACKGROUND_AUDIO_ENABLED TRUE
    REQUIRES_FULL_SCREEN TRUE
    STATUS_BAR_HIDDEN TRUE
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(TrompeteFXData SOURCES Resources/naipe_samples.flac)
juce_generate_juce_header(TrompeteFX)

target_sources(TrompeteFX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(TrompeteFX PRIVATE cxx_std_17)

target_compile_definitions(TrompeteFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_FLAC=1
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TrompeteFX
    PRIVATE
        TrompeteFXData
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
