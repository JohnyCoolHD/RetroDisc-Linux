cmake_minimum_required(VERSION 3.16)

project(RetroDiscLinux)


# ================================================================
# C++
# ================================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ================================================================
# DEPENDENCIES
# ================================================================

find_package(
    nlohmann_json
    REQUIRED
)


# ================================================================
# SOURCES
#
# Every .cpp below src/ is picked up automatically, so a new
# function file never has to be added by hand.
# ================================================================

file(
    GLOB_RECURSE
    RETRODISC_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)


add_executable(
    RetroDisc

    ${RETRODISC_SOURCES}
)


target_include_directories(
    RetroDisc

    PRIVATE

    "${CMAKE_SOURCE_DIR}/include"
)


target_link_libraries(
    RetroDisc

    PRIVATE

    nlohmann_json::nlohmann_json
)
