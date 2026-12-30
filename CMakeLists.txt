cmake_minimum_required(VERSION 3.20)
project(CreatureTerrainTiltFix LANGUAGES CXX)

add_library(CreatureTerrainTiltFix SHARED
    src/main.cpp
    src/stutter_fix.cpp
    src/tilt_fix.cpp
    src/height_fix.cpp
    src/corpse_fix.cpp
    src/hooks.cpp
    src/game/ragdoll.cpp
    src/support/log.cpp
    src/support/modules.cpp
)
target_compile_features(CreatureTerrainTiltFix PRIVATE cxx_std_20)
target_include_directories(CreatureTerrainTiltFix PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(MSVC)
    target_compile_options(CreatureTerrainTiltFix PRIVATE /W4 /EHsc /FIcompat.hpp)
    target_link_libraries(CreatureTerrainTiltFix PRIVATE user32)
endif()

set_target_properties(CreatureTerrainTiltFix PROPERTIES
    OUTPUT_NAME CreatureTerrainTiltFix
    PREFIX ""
    SUFFIX ".dll"
)
