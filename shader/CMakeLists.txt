cmake_minimum_required(VERSION 3.15)
project(shader)

# Shader include files — used via #include
set(SHADER_HEADER_PATH
  src/octree.glsl
  src/camera.glsl
)

# Shader source files to compile
set(SHADER_SRC
  quad.vert
  tracer.frag
  tracer_beam.frag
)

# Output directory for SPIR-V
set(SPIRV_OUTPUT_DIR ${CMAKE_CURRENT_LIST_DIR}/include/spirv)

# Find glslc compiler
find_program(GLSLC glslc)

set(SHADER_U32)

if (GLSLC)
  message(STATUS "Found glslc: ${GLSLC}")
  foreach(SHADER_FILE IN LISTS SHADER_SRC)
    set(INPUT ${CMAKE_CURRENT_LIST_DIR}/src/${SHADER_FILE})
    set(OUTPUT ${SPIRV_OUTPUT_DIR}/${SHADER_FILE}.u32)

    add_custom_command(
      OUTPUT ${OUTPUT}
      COMMAND ${GLSLC} ${INPUT} -I ${CMAKE_CURRENT_LIST_DIR}/src -o ${OUTPUT} -O -Os -mfmt=num --target-env=vulkan1.1
      DEPENDS ${INPUT} ${SHADER_HEADER_PATH}
      COMMENT "Compiling ${SHADER_FILE} to SPIR-V"
      VERBATIM
    )

    list(APPEND SHADER_U32 ${OUTPUT})
  endforeach()
else()
  message(WARNING "glslc not found! Using precompiled SPIR-V shaders from ${SPIRV_OUTPUT_DIR}")

  # Just reference precompiled shaders that should already exist
  foreach(SHADER_FILE IN LISTS SHADER_SRC)
    list(APPEND SHADER_U32 ${SPIRV_OUTPUT_DIR}/${SHADER_FILE}.u32)
  endforeach()
endif()

# Interface library (no linking needed, just includes)
add_library(shader INTERFACE ${SHADER_U32})
target_include_directories(shader INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)
