#
# Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.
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

# ==========================================
# Project setup
# ==========================================
project(glfwpp VERSION 1.0 LANGUAGES CXX)

# ---------------------------
# Options
# ---------------------------
option(GLFWPP_BUILD_EXAMPLES "Build glfwpp examples" OFF)
option(GLFWPP_WARNINGS_AS_ERRORS "Treat warnings as errors" ON)
option(GLFWPP_ENABLE_LTO "Enable link-time optimization" ON)

# ==========================================
# C++ Standard & Compiler settings
# ==========================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default build type (Release if unspecified)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose build type" FORCE)
endif()

# Hide internal symbols for smaller & cleaner binaries
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(ADDITIONAL_DEPS "")  # default empty
# ==========================================
# GLFW Dependency (static)
# ==========================================
if(NOT TARGET glfw)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

  if(WIN32)
    set(GLFW_BUILD_WIN32 ON CACHE BOOL "" FORCE)
  elseif(APPLE)
    set(GLFW_BUILD_COCOA ON CACHE BOOL "" FORCE)
  elseif(UNIX AND NOT APPLE)
    set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
    set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
    set(ADDITIONAL_DEPS X11 wayland-client
                        wayland-cursor
                        wayland-egl
                        pthread dl m)
  endif()

  # Add GLFW as a subdirectory (dependency)
  add_subdirectory(lib/glfw EXCLUDE_FROM_ALL)
endif()

# ==========================================
# Library: glfwpp
# ==========================================
add_library(glfwpp STATIC
  src/glfw.cpp
  src/joystick.cpp
  src/monitor.cpp
  src/window.cpp
)

# Public headers
target_include_directories(glfwpp
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Link dependencies
target_link_libraries(glfwpp PUBLIC glfw PRIVATE ${ADDITIONAL_DEPS})
target_compile_features(glfwpp PUBLIC cxx_std_20)
target_compile_definitions(glfwpp PRIVATE GLFWPP_VERSION="${PROJECT_VERSION}")

# ==========================================
# Compiler warnings & optimizations
# ==========================================
if(MSVC)
  target_compile_options(glfwpp PRIVATE /O2 /permissive- /EHsc)
  if(GLFWPP_WARNINGS_AS_ERRORS)
    target_compile_options(glfwpp PRIVATE /WX)
  endif()
else()
  target_compile_options(glfwpp PRIVATE -O3 -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  if(GLFWPP_WARNINGS_AS_ERRORS)
    target_compile_options(glfwpp PRIVATE -Werror)
  endif()

  # Link-time optimization (LTO)
  if(GLFWPP_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error)
    if(ipo_supported)
      set_property(TARGET glfwpp PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    else()
      message(WARNING "IPO/LTO not supported: ${ipo_error}")
    endif()
  endif()
endif()

# ---------------------------
# Examples
# ---------------------------
if (GLFWPP_BUILD_EXAMPLES)
  # Find the GLEW & OPENGL package
  find_package(GLEW REQUIRED)
  find_package(OpenGL REQUIRED)

  # Add imgui library
  add_library(imgui
    lib/imgui/imgui.cpp
    lib/imgui/imgui_demo.cpp
    lib/imgui/imgui_draw.cpp
    lib/imgui/imgui_tables.cpp
    lib/imgui/imgui_widgets.cpp
    lib/imgui/backends/imgui_impl_glfw.cpp
    lib/imgui/backends/imgui_impl_opengl3.cpp
  )
  target_include_directories(imgui PUBLIC lib/imgui lib/imgui/backends)
  
  # Link the libraries
  target_link_libraries(imgui glfw GLEW::GLEW)

  # Enable or disable benchmarking based on the BENCHMARK option
  option(BENCHMARCH "Enable benchmarking" OFF)
  
  add_executable(glfwpp_example_basic test/basic.cpp)
  target_link_libraries(glfwpp_example_basic OpenGL::GL GLEW::glew glfwpp)
  
  add_executable(glfwpp_example_events test/events.cpp)
  target_link_libraries(glfwpp_example_events OpenGL::GL GLEW::glew glfwpp)
  
  add_executable(glfwpp_example_window_attributes test/window_attributes.cpp)
  target_link_libraries(glfwpp_example_window_attributes OpenGL::GL GLEW::glew glfwpp)
  
  add_executable(glfwpp_example_imgui_integration test/imgui_integration.cpp)
  target_link_libraries(glfwpp_example_imgui_integration OpenGL::GL GLEW::glew glfwpp imgui)
  
  add_executable(glfwpp_example_multiple_windows test/multiple_windows.cpp)
  target_link_libraries(glfwpp_example_multiple_windows OpenGL::GL GLEW::glew glfwpp)

  if (BENCHMARCH)
    target_compile_definitions(glfwpp_example_basic PRIVATE BENCHMARCH)
  endif()
endif()

