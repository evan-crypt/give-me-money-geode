cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64")
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(GiveMeMoney VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/Paywall.cpp
    src/Ads.cpp
    src/AdView.mm
)

set_source_files_properties(src/AdView.mm PROPERTIES
    COMPILE_OPTIONS "-fobjc-arc"
    SKIP_PRECOMPILE_HEADERS ON
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

target_link_libraries(${PROJECT_NAME}
    "-framework AVFoundation"
    "-framework CoreMedia"
    "-framework QuartzCore"
    "-framework UIKit"
)

setup_geode_mod(${PROJECT_NAME})
