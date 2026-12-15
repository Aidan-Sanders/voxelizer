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
#ifndef GLFWPP_GLFW_HPP
#define GLFWPP_GLFW_HPP

#include "event.hpp"
#include "joystick.hpp"
#include "monitor.hpp"
#include "version.hpp"
#include "window.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <stdexcept>

namespace glfw
{

// Typedef for GLFW function pointers
using glproc = GLFWglproc;

// Internal implementation namespace for GLFW callbacks
namespace impl
{
// Error callback function for GLFW
inline void error_callback(int error_code, const char *err);

// Monitor callback function for GLFW
inline void monitor_callback(GLFWmonitor *mon, int event_type);

// Joystick callback function for GLFW
inline void joystick_callback(int jid, int event_type);

} // namespace impl

// Structure representing initialization hints for GLFW version 3.3 and above
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
struct init_hints
{
  bool cocoa_chdir_resources = true; // Whether to change the current working
                                     // directory for Cocoa resources
  bool cocoa_menubar = true; // Whether to create a minimal menu bar for Cocoa

  // Apply the initialization hints
  void apply() const
  {
    glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, cocoa_chdir_resources);
    glfwInitHint(GLFW_COCOA_MENUBAR, cocoa_menubar);
  }
};
#endif

// GLFW library management class
struct glfw_library
{
private:
  glfw_library() = default;

public:
  ~glfw_library();

  // Friend function to initialize the GLFW library
  friend glfw_library init();
};

// Function to initialize the GLFW library
[[nodiscard]] glfw_library init();

// Function to check if raw mouse motion is supported (for GLFW version 3.3 and
// above)
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
[[nodiscard]] bool raw_mouse_motion_supported();
#endif

// Function to set the clipboard content as a string
void set_clipboard_string(const char *content);

// Function to get the clipboard content as a string
[[nodiscard]] const char *get_clipboard_string();

// Function to check if a specific GLFW extension is supported
[[nodiscard]] bool extension_supported(const char *extension_name);

// Function to get the function pointer for a specific OpenGL or GLFW extension
// function
[[nodiscard]] glproc get_proc_address(const char *proc_name);

// Function to check if Vulkan is supported by GLFW
[[nodiscard]] bool vulkan_supported();

// Function to get the list of required Vulkan instance extensions for GLFW
[[nodiscard]] std::vector<const char *> get_required_instance_extensions();

// Function to get the current time in seconds
[[nodiscard]] double get_time();

// Function to set the current time
void set_time(double time);

// Function to get the current timer value
[[nodiscard]] uint64_t get_timer_value();

// Function to get the timer frequency
[[nodiscard]] uint64_t get_timer_frequency();

} // namespace glfw

#endif // GLFWPP_GLFW_HPP
