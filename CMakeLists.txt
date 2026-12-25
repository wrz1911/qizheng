cmake_minimum_required(VERSION 3.25)

project(qizheng VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(qizheng_core STATIC src/core.cpp)
add_library(Qizheng::Core ALIAS qizheng_core)
target_compile_features(qizheng_core PUBLIC cxx_std_26)
target_include_directories(qizheng_core PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>")

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
