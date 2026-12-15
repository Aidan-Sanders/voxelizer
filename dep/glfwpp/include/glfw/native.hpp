//
// Copyright (c) 2023 RefugeStudios. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are not permitted without the express permission of
// RefugeStudios.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by RefugeStudios.
// Unauthorized use, reproduction, or distribution of this Software, or any
// portion of it, may result in severe civil and criminal penalties, and will be
// prosecuted to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM,
// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
// OR OTHER DEALINGS IN THE SOFTWARE.
//
#ifndef GLFW_NATIVE_HPP
#define GLFW_NATIVE_HPP

#include "monitor.hpp"
#include "window.hpp"
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace glfw
{
namespace native
{

#if defined(GLFW_EXPOSE_NATIVE_WIN32)

// Retrieve Win32 adapter name associated with a GLFW monitor
[[nodiscard]] inline const char *
get_win32_adapter(const glfw::monitor &monitor_)
{
  return glfwGetWin32Adapter(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve Win32 monitor name associated with a GLFW monitor
[[nodiscard]] inline const char *
get_win32_monitor(const glfw::monitor &monitor_)
{
  return glfwGetWin32Monitor(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve Win32 window handle associated with a GLFW window
[[nodiscard]] inline ::HWND get_win32_window(glfw::window &window_)
{
  return glfwGetWin32Window(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_WGL)

// Retrieve WGL context associated with a GLFW window
[[nodiscard]] inline ::HGLRC get_wgl_context(glfw::window &window_)
{
  return glfwGetWGLContext(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_COCOA)

// Retrieve Cocoa monitor ID associated with a GLFW monitor
[[nodiscard]] inline ::CGDirectDisplayID
get_cocoa_monitor(const glfw::monitor &monitor_)
{
  return glfwGetCocoaMonitor(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve Cocoa window ID associated with a GLFW window
[[nodiscard]] inline ::id get_cocoa_window(glfw::window &window_)
{
  return glfwGetCocoaWindow(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_NSGL)

// Retrieve NSGL context associated with a GLFW window
[[nodiscard]] inline ::id get_nsgl_context(glfw::window &window_)
{
  return glfwGetNSGLContext(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_X11)

// Retrieve X11 display connection
[[nodiscard]] inline ::Display *get_x11_display()
{
  return glfwGetX11Display();
}

// Retrieve X11 adapter information associated with a GLFW monitor
[[nodiscard]] inline ::RRCrtc get_x11_adapter(glfw::monitor &monitor_)
{
  return glfwGetX11Adapter(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve X11 monitor information associated with a GLFW monitor
[[nodiscard]] inline ::RROutput get_x11_monitor(glfw::monitor &monitor_)
{
  return glfwGetX11Monitor(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve X11 window ID associated with a GLFW window
[[nodiscard]] inline ::Window getX11Window(glfw::window &window_)
{
  return glfwGetX11Window(static_cast<GLFWwindow *>(window_));
}

// Set the X11 selection string
inline void set_x11_selection_string(const char *string_)
{
  glfwSetX11SelectionString(string_);
}

// Retrieve the X11 selection string
[[nodiscard]] inline const char *get_x11_selection_string()
{
  return glfwGetX11SelectionString();
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_GLX)

// Retrieve GLX context with a GLFW window
[[nodiscard]] inline ::GLXContext get_glx_context(glfw::window &window_)
{
  return glfwGetGLXContext(static_cast<GLFWwindow *>(window_));
}

// Retrieve GLX window associated with a GLFW window
[[nodiscard]] inline ::GLXWindow get_glx_window(glfw::window &window_)
{
  return glfwGetGLXWindow(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_WAYLAND)

// Retrieve Wayland display information
[[nodiscard]] inline ::wl_display *get_wayland_display()
{
  return glfwGetWaylandDisplay();
}

// Retrieve Wayland monitor information
[[nodiscard]] inline ::wl_output *get_wayland_monitor(glfw::monitor &monitor_)
{
  return glfwGetWaylandMonitor(static_cast<GLFWmonitor *>(monitor_));
}

// Retrieve Wayland window information
[[nodiscard]] inline ::wl_surface *get_wayland_window(glfw::window &window_)
{
  return glfwGetWaylandWindow(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_EGL)

// Retrieve EGL display information
[[nodiscard]] inline ::EGLDisplay get_egl_display()
{
  return glfwGetEGLDisplay();
}

// Retrieve EGL context information
[[nodiscard]] inline ::EGLContext get_egl_context(glfw::window &window_)
{
  return glfwGetEGLContext(static_cast<GLFWwindow *>(window_));
}

// Retrieve EGL surface information
[[nodiscard]] inline ::EGLSurface get_egl_surface(glfw::window &window_)
{
  return glfwGetEGLSurface(static_cast<GLFWwindow *>(window_));
}

#endif

#if defined(GLFW_EXPOSE_NATIVE_OSMESA)

// Retrieve OSMesa color buffer information along with its width, height,
// format, and data pointer.
[[nodiscard]] inline std::tuple<int, int, int, void *>
get_os_mesa_color_buffer(glfw::window &window_)
{
  int width, height, format;
  void *buffer;
  glfwGetOSMesaColorBuffer(static_cast<GLFWwindow *>(window_), &width, &height,
                           &format, &buffer);
  return {width, height, format, buffer};
}

// Retrieve OSMesa depth buffer information along with its width, height, bytes
// per value, and data pointer.
[[nodiscard]] inline std::tuple<int, int, int, void *>
get_os_mesa_depth_buffer(glfw::window &window_)
{
  int width, height, bytes_per_value;
  void *buffer;
  glfwGetOSMesaDepthBuffer(static_cast<GLFWwindow *>(window_), &width, &height,
                           &bytes_per_value, &buffer);
  return {width, height, bytes_per_value, buffer};
}

// Retrieve the OSMesa rendering context associated with a GLFW window.
[[nodiscard]] inline ::OSMesaContext get_os_mesa_context(glfw::window &window_)
{
  return glfwGetOSMesaContext(static_cast<GLFWwindow *>(window_));
}

#endif

} // namespace native
} // namespace glfw

#endif // GLFW_NATIVE_HPP