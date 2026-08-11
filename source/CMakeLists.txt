cmake_minimum_required(VERSION 3.16)
project(lira_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

# Strict warnings-as-errors, matching olli's CMakeLists.txt.
function(apply_strict_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${target} PRIVATE
                -Weverything
                -Werror
                -Wno-volatile
            )
        else()
            target_compile_options(${target} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wshadow
                -Wnon-virtual-dtor
                -Wold-style-cast
                -Wcast-align
                -Wunused
                -Woverloaded-virtual
                -Wconversion
                -Wsign-conversion
                -Wmisleading-indentation
                -Werror
                -Wno-volatile
            )
        endif()
    endif()
endfunction()

add_library(tts tts.cpp)
target_link_libraries(tts PUBLIC Threads::Threads)
apply_strict_warnings(tts)

add_executable(tts_demo main.cpp)
target_link_libraries(tts_demo PRIVATE tts)
apply_strict_warnings(tts_demo)
