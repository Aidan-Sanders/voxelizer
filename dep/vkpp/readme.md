# Vulkan Framework - vkpp
![windows mingw workflow](https://github.com/refuge-studios/vkpp/actions/workflows/windows-mingw.yml/badge.svg)
![windows msvc workflow](https://github.com/refuge-studios/vkpp/actions/workflows/windows-msvc.yml/badge.svg)
![linux workflow](https://github.com/refuge-studios/vkpp/actions/workflows/linux.yml/badge.svg)

![vkpp logo](https://github.com/refuge-studios/vkpp/blob/main/.github/logo.png)

### Overview:
vkpp is a Vulkan abstraction framework designed to simplify the development of Vulkan-based applications. This framework provides a set of abstractions and features that enhance the Vulkan API, making it more accessible and developer-friendly.

### Clone:
```
git clone --recursive git@github.com:refuge-studios/glfwpp.git
```
Alternatively, if you don't used the --recursive option, you can type:
```
git submodule init
git submodule update
```
```
cmake -B build -G "Ninja"
cmake --build build
```
### Features:

#### Vulkan Object Abstraction
vkpp abstracts Vulkan objects, providing a higher-level interface for handling Vulkan-specific entities. This abstraction simplifies Vulkan usage and allows developers to focus on application logic rather than intricate Vulkan details.

#### Render Graph
The framework includes a powerful render graph system with the following features:

- **Automatic Pass Scheduling:** The render graph system automatically schedules rendering passes, streamlining the creation and execution of complex rendering pipelines.

- **Optimal Resource Allocation:** Efficient resource allocation is handled by the render graph, ensuring that resources are utilized optimally based on the dependencies between rendering passes.

- **Last Frame Resource Access:** The render graph facilitates easy access to resources from the previous frame, simplifying the implementation of effects that require information from the previous frame.

- **Async Compute and Transfer (WIP):** Work is in progress to support asynchronous compute and transfer operations within the render graph, enhancing performance and concurrency.

### Dependencies
The vkpp framework relies on the following dependencies:

- [glfw](https://github.com/glfw/glfw) : A multi-platform library for OpenGL, OpenGL ES, Vulkan, window and input 
- [imgui](https://github.com/ocornut/imgui) : Graphical User interface
- [volk](https://github.com/zeux/volk) : A meta-loader for Vulkan that allows for easy Vulkan API function loading.
- [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) : Vulkan API, leveraging its power and flexibility for high-performance graphics rendering.
- [VulkanMemoryAllocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator) : A library for Vulkan memory management that provides easy-to-use allocation and deallocation of Vulkan memory.


-----
### License:
```
Copyright (c) 2023-2024 REFUGE STUDIOS PTY LTD. All rights reserved.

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
