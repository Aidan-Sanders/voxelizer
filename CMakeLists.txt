cmake_minimum_required(VERSION 3.15)

# Project Name and Version
project(ussvdag VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# Default to Release if no build type is set
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
endif()

if(MINGW)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static -static-libgcc -static-libstdc++")
endif()

# ----------------------------------------------------------------------------
# OpenGL
# ----------------------------------------------------------------------------
find_package(OpenGL REQUIRED)


# ----------------------------------------------------------------------------
# VKPP: Vulkan Framework
# ----------------------------------------------------------------------------
add_subdirectory(dep/vkpp)
add_subdirectory(shader)

# ----------------------------------------------------------------------------
# GLFWPP
# ----------------------------------------------------------------------------
add_subdirectory(dep/glfwpp)

# ----------------------------------------------------------------------------
# GLAD
# ----------------------------------------------------------------------------
add_subdirectory(dep/glad)

# ----------------------------------------------------------------------------
# Oasis
# ----------------------------------------------------------------------------
add_subdirectory(dep/Oasis)

# ----------------------------------------------------------------------------
# ImGui
# ----------------------------------------------------------------------------
add_library(imgui
  dep/imgui/imgui.cpp
  dep/imgui/imgui_demo.cpp
  dep/imgui/imgui_draw.cpp
  dep/imgui/imgui_tables.cpp
  dep/imgui/imgui_widgets.cpp
  dep/imgui/backends/imgui_impl_glfw.cpp
  dep/imgui/backends/imgui_impl_opengl3.cpp
 )
target_include_directories(imgui PUBLIC dep/imgui dep/imgui/backends)
target_link_libraries(imgui 
  PRIVATE OpenGL::GL 
  PRIVATE glfw
  PRIVATE glad)

# ----------------------------------------------------------------------------
# Native File Dialog Extended
# ----------------------------------------------------------------------------
add_subdirectory(dep/nativefiledialog-extended)

# ----------------------------------------------------------------------------
# Assimp
# ----------------------------------------------------------------------------
# Assimp Options
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE) # this needs to be ON for workflow
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)

# Optional: turn off unused importers to speed up build
set(ASSIMP_BUILD_M3D_IMPORTER OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_M3D_EXPORTER OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_USD_IMPORTER OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_USD_VERBOSE_LOGS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_VRML_IMPORTER OFF CACHE BOOL "" FORCE)

# Optional: use system ccache if available
set(ASSIMP_BUILD_USE_CCACHE ON CACHE BOOL "" FORCE)

# Only needed if you want static linking
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

add_subdirectory(dep/assimp)

# ----------------------------------------------------------------------------
# Executable
# ----------------------------------------------------------------------------
add_executable(viewer 
  src/main.cpp 
  src/camera/camera.cpp
  src/renderer/stb_image.cpp
  src/renderer/scene_loader.cpp
  src/renderer/renderer.cpp
  src/renderer/renderer_backend.cpp
  src/renderer/renderer_opengl.cpp 
  src/renderer/renderer_vulkan.cpp
  src/shader_program.cpp
  src/octree_tracer/octree_tracer_opengl.cpp
  src/octree_tracer/octree_tracer_vulkan.cpp)

target_link_libraries(viewer 
  PRIVATE assimp
  PRIVATE glm::glm
  PRIVATE OpenGL::GL 
  PRIVATE glfwpp
  PRIVATE vkpp::vulkan 
  PRIVATE vkpp::glfw 
  PRIVATE vkpp::imgui
  PRIVATE nfd
  PRIVATE spdlog
  PRIVATE glad 
  PRIVATE imgui
  PRIVATE shader
  PRIVATE oasis)

#  target_compile_options(test_viewer PRIVATE -fsanitize=address -fno-omit-frame-pointer)
#  target_link_options(test_viewer PRIVATE -fsanitize=address)
  
# Install the binary
install(TARGETS viewer RUNTIME DESTINATION .)