//
// Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are not permitted without the express permission of Refuge
// Studios Pty Ltd.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by Refuge Studios Pty
// Ltd. Unauthorized use, reproduction, or distribution of this Software, or any
// portion of it, may result in severe civil and criminal penalties and will be
// prosecuted to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM,
// DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR
// OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE
// USE OR OTHER DEALINGS IN THE SOFTWARE.
//
#ifndef GLFWPP_MONITOR_HPP
#define GLFWPP_MONITOR_HPP

#include "event.hpp"
#include "helper.hpp"
#include <tuple>
#include <vector>

namespace glfw
{

// Alias for GLFW video mode and gamma ramp structures
using video_mode = GLFWvidmode;
using gamma_ramp = GLFWgammaramp;

// Class representing a monitor
class monitor
{
private:
  GLFWmonitor *_handle;

public:
  // Default constructor initializing the handle to nullptr
  monitor() : monitor{nullptr} {}

  // Constructor taking a GLFW monitor handle
  explicit monitor(GLFWmonitor *handle) : _handle{handle} {}

  // Copy constructor is default
  monitor(const monitor &) = default;

  // Copy assignment operator is default
  monitor &operator=(const monitor &) = default;

  // Conversion operator to retrieve the GLFW monitor handle
  operator GLFWmonitor *() const { return _handle; }

  // Explicitly delete the conversion to bool to avoid unintended conversions
  explicit operator bool() const = delete;

  // Function to get the position of the monitor in screen coordinates
  [[nodiscard]] std::tuple<int, int> get_pos() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Function to get the work area of the monitor in screen coordinates
  [[nodiscard]] std::tuple<int, int, int, int> get_work_area() const;

#endif

  // Function to get the physical size of the monitor in millimeters
  [[nodiscard]] std::tuple<int, int> get_physical_size() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Function to get the content scale of the monitor
  [[nodiscard]] std::tuple<float, float> get_content_scale() const;

#endif

  // Function to get the name of the monitor
  [[nodiscard]] const char *get_name() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Function to set the user pointer associated with the monitor
  void set_user_pointer(void *ptr);

  // Function to get the user pointer associated with the monitor
  [[nodiscard]] void *get_user_pointer() const;

#endif

  // Function to get a vector of supported video modes for the monitor
  [[nodiscard]] std::vector<video_mode> get_video_modes() const;

  // Function to get the current video mode of the monitor
  [[nodiscard]] video_mode get_video_mode() const;

  // Function to set the gamma correction value for the monitor
  void set_gamma(float gamma);

  // Function to get the current gamma ramp of the monitor
  [[nodiscard]] gamma_ramp get_gamma_ramp() const;

  // Function to set the gamma ramp for the monitor
  void set_gamma_ramp(const gamma_ramp &ramp);
};

// Function to retrieve a vector of monitors connected to the system
[[nodiscard]] std::vector<monitor> get_monitors();

// Function to retrieve the primary monitor
[[nodiscard]] monitor get_primary_monitor();

// Enum class representing different types of monitor events
enum class monitor_event_type : int
{
  connected = GLFW_CONNECTED,
  disconnected = GLFW_DISCONNECTED
};

// Event for monitor connection/disconnection events
inline event<monitor, monitor_event_type> monitor_event;

} // namespace glfw

#endif // GLFWPP_MONITOR_HPP