cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
project(equalizer-plugin VERSION 1.0.0 LANGUAGES C CXX)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Skipped when a parent project (the "plugins" workspace) already provides them.
if(NOT TARGET juce::juce_core)
    add_subdirectory(libs/JUCE EXCLUDE_FROM_ALL)
endif()
if(NOT TARGET plugin_core)
    add_subdirectory(libs/plugin-core)
endif()

pc_add_plugin(equalizer-plugin
    NAME "Equalizer"
    CODE Eqlz
    DESCRIPTION "24-band parametric equalizer with zero-latency and linear-phase modes"
    VST3 Fx EQ
    SOURCES source/Processor.cpp source/Editor.cpp
    TESTS tests/Tests.cpp)
