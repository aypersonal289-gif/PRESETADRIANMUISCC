cmake_minimum_required(VERSION 3.22)
project(PresetAdrianMuisc VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()
if(DEFINED JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
endif()
juce_add_plugin(ADM
  PRODUCT_NAME "PRESET ADRIANMUISC"
  COMPANY_NAME "ADRIANMUISC"
  PLUGIN_MANUFACTURER_CODE Admu
  PLUGIN_CODE Pamv
  FORMATS VST3
  VST3_CATEGORIES Fx Dynamics
  COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(ADMData SOURCES Resources/header.png)
target_sources(ADM PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ADM PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(ADM PRIVATE ADMData juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)

option(ADM_TESTS "Compilar pruebas" ON)
if(ADM_TESTS)
  add_executable(ADMTests Tests/test.cpp)
  target_link_libraries(ADMTests PRIVATE ADM juce::juce_audio_utils juce::juce_dsp)
  target_include_directories(ADMTests PRIVATE $<TARGET_PROPERTY:ADM,INCLUDE_DIRECTORIES>)
  target_compile_definitions(ADMTests PRIVATE $<TARGET_PROPERTY:ADM,COMPILE_DEFINITIONS>)
endif()
