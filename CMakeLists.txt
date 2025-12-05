cmake_minimum_required(VERSION 3.22)

project(VoidFilter VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE Configuration
if(NOT JUCE_ROOT)
    # Try to find JUCE using FetchContent
    include(FetchContent)
    
    FetchContent_Declare(
        juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 7.0.9
    )
    
    FetchContent_MakeAvailable(juce)
else()
    # If JUCE_ROOT is set, use it directly
    add_subdirectory(${JUCE_ROOT} ${CMAKE_CURRENT_BINARY_DIR}/juce)
endif()

# Plugin configuration
juce_add_plugin(VoidFilter
    COMPANY_NAME "VoidFilter"
    PLUGIN_MANUFACTURER_CODE Vflt
    PLUGIN_CODE Vflt
    FORMATS VST3 Standalone
    PRODUCT_NAME "VoidFilter"
    DESCRIPTION "A stable highpass/lowpass/bandpass filter plugin"
    PLUGIN_VERSION 1.0.0
)

# Source files
target_sources(VoidFilter PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/FilterDSP.h
)

# JUCE modules
target_link_libraries(VoidFilter PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_dsp
)

# Compiler flags for optimization
target_compile_definitions(VoidFilter PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# Platform-specific settings
if(APPLE)
    target_compile_options(VoidFilter PRIVATE
        -Ofast
        -ffast-math
        -funroll-loops
    )
elseif(MSVC)
    target_compile_options(VoidFilter PRIVATE
        /O2
        /fp:fast
    )
else()
    target_compile_options(VoidFilter PRIVATE
        -Ofast
        -ffast-math
        -funroll-loops
    )
endif()

