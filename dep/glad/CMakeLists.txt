cmake_minimum_required(VERSION 3.10)
project(GLAD LANGUAGES C)

# Include source files
set(GLAD_SRC src/gl.c)
set(GLAD_INCLUDE_DIR include)

# Create the GLAD static library
add_library(glad STATIC ${GLAD_SRC})

# Set include directories
target_include_directories(glad PUBLIC ${GLAD_INCLUDE_DIR})
