#
# Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without modification,
# are not permitted without the express permission of Refuge Studios Pty Ltd.
#
# This software and associated documentation files (the "Software") may only be
# used in connection with products or services provided by Refuge Studios Pty Ltd.
# Unauthorized use, reproduction, or distribution of this Software, or any portion
# of it, may result in severe civil and criminal penalties and will be prosecuted
# to the maximum extent possible under law.
#
# THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
# PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
# OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
# OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
#
cmake_minimum_required(VERSION 3.15)

project(oasis VERSION 1.0
              LANGUAGES CXX C
              HOMEPAGE_URL "https://oasis.refugestudios.com.au")


# ----------------------------------------------------------------------------
# Global Configuration
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Options
option(OASIS_BUILD_EXAMPLES "Build Examples" OFF)
option(OASIS_BUILD_TESTS    "Build Tests" OFF)
option(OASIS_BUILD_DOCS     "Build Documentation" OFF)
option(OASIS_BUILD_INSTALL  "Generate Installation" OFF)

# Default build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Windows Definitions
if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
  add_definitions(-D_USE_MATH_DEFINES -DNOMINMAX -DWIN32_LEAN_AND_MEAN)
endif()


# Static link for MinGW
if (MINGW)
  set(CMAKE_EXE_LINKER_FLAGS "-static-libgcc -static-libstdc++ -static")
endif()

# MSVC Release subsystem setting (no console window)
if (MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
  set(CMAKE_EXE_LINKER_FLAGS_RELEASE
    "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup"
  )
endif()

# Interprocedural Optimization (LTO)
if (CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT MINGW)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT IPO_SUPPORTED)
  if (IPO_SUPPORTED)
    message(STATUS "IPO / LTO enabled")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
  endif()
endif()

# Release Optimization
if (CMAKE_BUILD_TYPE STREQUAL "Release")
  if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Ofast")
  endif()
endif()

# Function: Enable Address Sanitizer
function(enable_asan target)
  if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address)
  else()
    message(WARNING "Address Sanitizer not supported for compiler ${CMAKE_CXX_COMPILER_ID}")
  endif()
endfunction()

# ----------------------------------------------------------------------------
# Spdlog
# ----------------------------------------------------------------------------
add_subdirectory(dep/fmt)
add_subdirectory(dep/spdlog)

# ----------------------------------------------------------------------------
# LibFork
# ----------------------------------------------------------------------------
add_subdirectory(dep/libfork)


# ----------------------------------------------------------------------------
# Parallel Hashmap
# ----------------------------------------------------------------------------
add_subdirectory(dep/parallel-hashmap)

# ----------------------------------------------------------------------------
# GLM
# ----------------------------------------------------------------------------
set(GLM_ENABLE_CXX_20 ON)
if (CMAKE_BUILD_TYPE STREQUAL "Release")
  set(GLM_ENABLE_FAST_MATH ON)
  set(GLM_ENABLE_SIMD_SSE2 ON)
  set(GLM_ENABLE_SIMD_SSE3 ON)
  set(GLM_ENABLE_SIMD_SSSE3 ON)
  set(GLM_ENABLE_SIMD_SSE4_1 ON)
  set(GLM_ENABLE_SIMD_SSE4_2 ON)
  set(GLM_ENABLE_SIMD_AVX ON)
  set(GLM_ENABLE_SIMD_AVX2 ON)
  set(GLM_ENABLE_SIMD_NEON ON)
  set(GLM_FORCE_PURE ON)
endif()

add_subdirectory(dep/glm EXCLUDE_FROM_ALL)


# ----------------------------------------------------------------------------
# Library
# ----------------------------------------------------------------------------
add_library(oasis STATIC
  src/octree_cluster.cpp
  src/octree_editor.cpp
  src/octree_encodings.cpp
  src/octree_helpers.cpp
  src/octree_node.cpp
  src/octree.cpp
)

target_link_libraries(oasis PRIVATE
  glm::glm
  spdlog
  fmt::fmt
  libfork::libfork
)


target_link_libraries(oasis PRIVATE glm::glm phmap)

target_include_directories(oasis PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(oasis PRIVATE -mavx) # for AVX

target_compile_features(oasis PRIVATE c_std_11 cxx_std_20)
