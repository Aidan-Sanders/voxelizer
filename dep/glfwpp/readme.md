# GLFW C++ Wrapper - glfwpp
![windows mingw workflow](https://github.com/refuge-studios/glfwpp/actions/workflows/windows-mingw.yml/badge.svg)
![windows msvc workflow](https://github.com/refuge-studios/glfwpp/actions/workflows/windows-msvc.yml/badge.svg)
![linux workflow](https://github.com/refuge-studios/glfwpp/actions/workflows/linux.yml/badge.svg)
![mac workflow](https://github.com/refuge-studios/glfwpp/actions/workflows/mac.yml/badge.svg)


### Overview:
**glfwpp** is a C++ wrapper for the [GLFW](https://www.glfw.org/) library. 
It provides a clean, type-safe, and RAII-based interface for window management, input handling, and OpenGL/Vulkan context creation.
The goal of glfwpp is to simplify GLFW usage while maintaining high performance and minimal abstraction overhead.

### Clone the Repository:
```
git clone --recursive git@github.com:refuge-studios/glfwpp.git
```
If you cloned without `--recursive`, initialize submodules manually:
```
git submodule init
git submodule update
```

### Features:
#### 1. Error Handling
- Error handling is facilitated through exceptions, defined in the `error.hpp` header. This approach provides a robust mechanism for managing errors in a more expressive and structured manner.

#### 2. Strongly Typed Enums
- All GLFW constants are wrapped in scoped enums for type safety, preventing invalid or mismatched enum values at compile time.

#### 3. Namespace Organization
- All components reside under the glfw namespace to prevent naming collisions and improve code clarity in large projects.

#### 4. RAII Wrappers
- Resources are automatically managed via RAII, eliminating manual cleanup calls.
RAII wrappers are provided for:
  - `glfw::window`
  - `glfw::cursor`
  - `glfw::key_code`
  - `glfw::monitor`
  - `glfw::joystick`
  - `glfw::glfw_library`
- These objects automatically release their resources upon destruction.

#### 5. Event Handling
- The `glfw::event` system allows attaching any callable type (function, lambda, functor, etc.) as an event callback.
Although it uses `std::function`, the infrequent nature of events makes performance impact negligible.

#### 6. Structured Hints
- Initialization and window hints are organized into structures:
  - `glfw::init_hints`
  - `glfw::window_hints`
- This structured approach improves readability and reduces confusion from multiple GLFW function calls with raw enum values.

#### 7. Thin, Transparent Wrapping
- The API mirrors GLFW closely while adopting C++ idioms - making it easy to map between glfwpp and official GLFW documentation.

#### 8. Lightweight and Efficient
- glfwpp adds minimal overhead beyond what GLFW already provides.
Exceptions and event wrappers have negligible impact for most applications.

#### 9. Vulkan Compatibility
- Fully compatible with Vulkan, making it ideal for Vulkan-based renderers.

### Building glfwpp
#### Prerequisites
Ensure you have the following installed:

- CMake (>= 3.16)
- C++20 (or newer) compiler (GCC, Clang, or MSVC)
- GLFW (included as submodule)
- Vulkan SDK (optional, for Vulkan projects)

#### Build Instructions
```
# 1. Clone (with submodules)
git clone --recursive git@github.com:refuge-studios/glfwpp.git
cd glfwpp

# 2. Create a build directory
mkdir build && cd build

# 3. Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# 4. Build
cmake --build .
```

-----
### License:
```
Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are not permitted without the express permission of Refuge Studios Pty Ltd.

This software and associated documentation files (the "Software") may only be
used in connection with products or services provided by Refuge Studios Pty Ltd.
Unauthorized use, reproduction, or distribution of this Software, or any portion
of it, may result in severe civil and criminal penalties and will be prosecuted
to the maximum extent possible under law.

THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```