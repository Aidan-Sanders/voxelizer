cmake_minimum_required(VERSION 3.15)
project(vkpp LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

option(VKPP_BUILD_EXAMPLES "Build Examples" OFF)

# Default to Release if no build type is set
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
endif()

# Enable Link Time Optimization
include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error)
if(ipo_supported)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()

# Set optimized release flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native -flto")
elseif(MSVC)
  set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG /GL")
endif()

# Strip Symbols in Release
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")
endif()

if(MINGW)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static -static-libgcc -static-libstdc++")
endif()

# ----------------------------------------------------------------------------
# Platform-Specific Vulkan Defines
# ----------------------------------------------------------------------------
if(WIN32)
  set(VK_PLATFORM_DEFINE VK_USE_PLATFORM_WIN32_KHR)
elseif(APPLE)
  set(VK_PLATFORM_DEFINE VK_USE_PLATFORM_METAL_EXT)
elseif(UNIX AND NOT APPLE)
  set(VK_PLATFORM_DEFINE
    VK_USE_PLATFORM_XCB_KHR
    VK_USE_PLATFORM_XLIB_KHR
    VK_USE_PLATFORM_WAYLAND_KHR)
endif()

# ----------------------------------------------------------------------------
# Vulkan-Headers
# ----------------------------------------------------------------------------
set(VULKAN_HEADERS_ENABLE_INSTALL OFF CACHE BOOL "Disable install target")
set(VULKAN_HEADERS_ENABLE_TESTS OFF CACHE BOOL "Disable test target")
set(VULKAN_HEADERS_ENABLE_MODULE OFF CACHE BOOL "No module build")
set(VULKAN_HEADERS_ENABLE_MODULE_STD OFF CACHE BOOL "No std import module")

add_subdirectory(lib/Vulkan-Headers)

set(VULKAN_HEADERS_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib/Vulkan-Headers/include")

# ----------------------------------------------------------------------------
# Volk
# ----------------------------------------------------------------------------
set(VOLK_STATIC_DEFINES ${VK_PLATFORM_DEFINE})
set(VOLK_PULL_IN_VULKAN OFF) # Don't pull Vulkan headers from SDK

add_subdirectory(lib/volk)
target_include_directories(volk PRIVATE ${VULKAN_HEADERS_PATH})

# ----------------------------------------------------------------------------
# GLFW
# ----------------------------------------------------------------------------
if(NOT TARGET glfw)
  # Only add glfw if it hasn't been defined already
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
  endif()

  add_subdirectory(lib/glfw EXCLUDE_FROM_ALL)
endif()

# ----------------------------------------------------------------------------
# Vulkan Memory Allocator (VMA)
# ----------------------------------------------------------------------------
add_subdirectory(lib/VulkanMemoryAllocator)

add_library(vkpp_dep_vulkan STATIC
  include/vkpp/vk_mem_alloc.cpp
)

target_include_directories(vkpp_dep_vulkan PUBLIC 
  lib/VulkanMemoryAllocator/include 
  ${VULKAN_HEADERS_PATH} 
  lib/volk
)

target_compile_definitions(vkpp_dep_vulkan PUBLIC VK_NO_PROTOTYPES)
target_link_libraries(vkpp_dep_vulkan PRIVATE volk GPUOpen::VulkanMemoryAllocator ${CMAKE_DL_LIBS})
target_compile_features(vkpp_dep_vulkan PUBLIC cxx_std_20)

# ----------------------------------------------------------------------------
# ImGui
# ----------------------------------------------------------------------------
add_library(vkpp_dep_imgui STATIC
  lib/imgui/imgui.cpp
  lib/imgui/imgui_draw.cpp
  lib/imgui/imgui_widgets.cpp
  lib/imgui/imgui_tables.cpp
  lib/imgui/backends/imgui_impl_glfw.cpp
)

target_include_directories(vkpp_dep_imgui PUBLIC 
  lib/imgui 
  lib/imgui/backends
)

target_link_libraries(vkpp_dep_imgui PRIVATE glfw)
target_compile_features(vkpp_dep_imgui PUBLIC cxx_std_20)

# ----------------------------------------------------------------------------
# VKPP Vulkan
# ----------------------------------------------------------------------------
add_library(vkpp_vulkan STATIC
  src/image_base.cpp 
  src/image.cpp 
  src/buffer_base.cpp 
  src/buffer.cpp 
  src/command_buffer.cpp 
  src/command_pool.cpp 
  src/device.cpp 
  src/instance.cpp 
  src/physical_device.cpp 
  src/queue.cpp 
  src/queue_selector.cpp 
  src/fence.cpp 
  src/semaphore.cpp
  src/image_view.cpp 
  src/render_pass.cpp 
  src/pipeline_base.cpp 
  src/pipeline_layout.cpp 
  src/descriptor_set_layout.cpp 
  src/shader_module.cpp 
  src/graphics_pipeline.cpp 
  src/compute_pipeline.cpp 
  src/framebuffer.cpp 
  src/descriptor_pool.cpp 
  src/descriptor_set.cpp 
  src/sampler.cpp 
  src/object_tracker.cpp 
  src/query_pool.cpp 
  src/framebuffer_base.cpp 
  src/imageless_framebuffer.cpp 
  src/allocator.cpp 
  src/acceleration_structure.cpp
)

add_library(vkpp::vulkan ALIAS vkpp_vulkan)
target_include_directories(vkpp_vulkan PUBLIC include)
target_link_libraries(vkpp_vulkan PUBLIC vkpp_dep_vulkan)

# ----------------------------------------------------------------------------
# VKPP Render Graph
# ----------------------------------------------------------------------------
add_library(vkpp_rendergraph STATIC
  src/rg/interface/alias.cpp 
  src/rg/interface/resource.cpp 
  src/rg/interface/pass.cpp 
  src/rg/interface/input.cpp 
  src/rg/interface/object.cpp 

  src/rg/executor/default/executor.cpp
  src/rg/executor/default/collection.cpp
  src/rg/executor/default/dependency.cpp
  src/rg/executor/default/metadata.cpp
  src/rg/executor/default/vk_allocation.cpp
  src/rg/executor/default/schedule.cpp
  src/rg/executor/default/vk_command.cpp
  src/rg/executor/default/vk_descriptor.cpp
  src/rg/executor/default/vk_runner.cpp
)

add_library(vkpp::rg ALIAS vkpp_rendergraph)
target_compile_definitions(vkpp_rendergraph PUBLIC VKPP_ENABLE_RG)
target_link_libraries(vkpp_rendergraph PUBLIC vkpp_vulkan)

# ----------------------------------------------------------------------------
# VKPP GLFW
# ----------------------------------------------------------------------------
add_library(vkpp_glfw STATIC
  src/glfw/surface.cpp 
  src/glfw/swapchain.cpp 
  src/glfw/swapchain_image.cpp 
  src/glfw/frame_manager.cpp 
  src/glfw/instance.cpp 
  src/glfw/physical_device.cpp 
  src/glfw/image_view.cpp 
  src/glfw/queue_selector.cpp 
)

add_library(vkpp::glfw ALIAS vkpp_glfw)
target_compile_definitions(vkpp_glfw PUBLIC VKPP_ENABLE_GLFW GLFW_STATIC)
target_link_libraries(vkpp_glfw PUBLIC vkpp_vulkan glfw)

# ----------------------------------------------------------------------------
# VKPP ImGui
# ----------------------------------------------------------------------------
add_library(vkpp_imgui STATIC
  src/imgui/imgui_helper.cpp 
  src/imgui/imgui_renderer.cpp 
)

add_library(vkpp::imgui ALIAS vkpp_imgui)
target_compile_definitions(vkpp_imgui PUBLIC VKPP_ENABLE_IMGUI)
target_link_libraries(vkpp_imgui PUBLIC vkpp_vulkan vkpp_glfw vkpp_dep_imgui)

# ----------------------------------------------------------------------------
# VKPP Examples
# ----------------------------------------------------------------------------
if (VKPP_BUILD_EXAMPLES)

  # Build Window
  add_executable(vkpp_test_window test/window/main.cpp)
  target_link_libraries(vkpp_test_window PRIVATE 
    vkpp::vulkan 
    vkpp::glfw 
    vkpp::imgui
  )
  
  install(TARGETS vkpp_test_window DESTINATION .)

  # Build Render Graph
  add_executable(vkpp_test_render_graph test/render_graph/main.cpp)
  target_link_libraries(vkpp_test_render_graph 
    PRIVATE vkpp::vulkan vkpp::glfw vkpp::imgui vkpp::rg
  )
  
  install(TARGETS vkpp_test_render_graph DESTINATION .)

  # Build Offscreen
  add_executable(vkpp_test_offscreen test/offscreen/main.cpp)
  target_link_libraries(vkpp_test_offscreen PRIVATE 
    vkpp::vulkan
  )

  install(TARGETS vkpp_test_offscreen DESTINATION .)

endif()