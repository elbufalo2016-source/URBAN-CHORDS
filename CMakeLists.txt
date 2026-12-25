cmake_minimum_required(VERSION 3.22)
project(UrbanChordsPro VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(UrbanChords
  PRODUCT_NAME "Urban Chords Pro"
  COMPANY_NAME "Urban Audio"
  PLUGIN_MANUFACTURER_CODE Urbn
  PLUGIN_CODE Uchp
  FORMATS VST3 AU
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE)
target_sources(UrbanChords PRIVATE Source/Plugin.cpp)
target_compile_definitions(UrbanChords PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(UrbanChords PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
