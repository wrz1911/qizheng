cmake_minimum_required(VERSION 3.25)

project(qizheng VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(tyme 1.5.0 CONFIG REQUIRED)

add_library(qizheng_core STATIC
    src/core.cpp
    src/mansion.cpp
    src/life.cpp
    src/self.cpp
    src/limit.cpp
    src/ganzhi.cpp
    src/four_pillars.cpp
    src/solar_terms.cpp
    src/dayun.cpp
    src/topocentric.cpp
    src/ten_gods.cpp
    src/ganzhi_relations.cpp
    src/ganzhi_nature.cpp
    src/suyao.cpp
    src/planetary_sun.cpp
    src/planetary_phase.cpp
    src/ziping_shensha.cpp
    src/stem_roots.cpp
    src/lunar.cpp
    src/huayao.cpp
    src/shensha.cpp
    src/star_pattern.cpp
    src/dignity.cpp
    src/helper.cpp
    src/wuxing.cpp
    src/ziqi.cpp
    src/chart.cpp
    src/ayanamsa.cpp
    src/sidereal.cpp
    src/map_projection.cpp
    src/local_time.cpp
    src/iana_time.cpp
    src/western.cpp)
add_library(Qizheng::Core ALIAS qizheng_core)
target_compile_features(qizheng_core PUBLIC cxx_std_26)
target_include_directories(qizheng_core PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>")
target_link_libraries(qizheng_core PRIVATE tyme::tyme)

add_library(qizheng_ephemeris STATIC
    src/ephemeris/spk.cpp
    src/ephemeris/jpl.cpp
    src/ephemeris/reduction.cpp
    src/ephemeris/time.cpp
    src/ephemeris/planetary_hours.cpp
    src/ephemeris/davison.cpp
    src/ephemeris/acg_timing.cpp
    src/ephemeris/mansion_star.cpp
    src/ephemeris/western_stars.cpp
    src/ephemeris/western_keys.cpp
    src/ephemeris/western_progressions.cpp)
add_library(Qizheng::Ephemeris ALIAS qizheng_ephemeris)
target_compile_features(qizheng_ephemeris PUBLIC cxx_std_26)
target_include_directories(qizheng_ephemeris PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(qizheng_ephemeris PUBLIC Qizheng::Core PRIVATE tyme::tyme)

add_library(qizheng_full INTERFACE)
add_library(Qizheng::Full ALIAS qizheng_full)
target_link_libraries(qizheng_full INTERFACE
    Qizheng::Core
    Qizheng::Ephemeris)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

option(QIZHENG_BUILD_APP "Build the optional libliui-based qizheng app" OFF)
if(QIZHENG_BUILD_APP)
    add_subdirectory(app)
endif()
