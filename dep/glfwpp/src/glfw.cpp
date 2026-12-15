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
#include "glfw/glfw.hpp"

namespace glfw
{
namespace impl
{

inline void error_callback(int error_code, const char *err)
{
  // Error handling philosophy as per
  // http://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p0709r4.pdf
  // (section 1.1) Application programmer errors. See the GLFW docs and fix the
  // code.
  assert(error_code != GLFW_NOT_INITIALIZED);
  assert(error_code != GLFW_NO_CURRENT_CONTEXT);
  assert(error_code != GLFW_NO_WINDOW_CONTEXT);
  assert(error_code != GLFW_INVALID_VALUE);

  // These errors should never occur
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  assert(error_code != GLFW_NO_ERROR);
#endif
  assert(error_code != GLFW_INVALID_ENUM);

  // Allocation failure must be treated separately
  if (error_code == GLFW_OUT_OF_MEMORY)
    throw std::bad_alloc();

  switch (error_code)
  {
  case GLFW_API_UNAVAILABLE:
    throw std::runtime_error(err);
  case GLFW_VERSION_UNAVAILABLE:
    throw std::runtime_error(err);
  case GLFW_PLATFORM_ERROR:
    throw std::runtime_error(err);
  case GLFW_FORMAT_UNAVAILABLE:
    throw std::runtime_error(err);
  default:
    assert(false);
  }
}

inline void monitor_callback(GLFWmonitor *monitor_, int event_type)
{
  monitor_event(monitor{monitor_}, monitor_event_type{event_type});
}

inline void joystick_callback(int jid_, int eventType_)
{
  _joystick_event(joystick{static_cast<decltype(joystick::joystick1)>(jid_)},
                  static_cast<joystick_event>(eventType_));
}
} // namespace impl

glfw_library::~glfw_library() { glfwTerminate(); }

glfw_library init()
{
  glfwSetErrorCallback(impl::error_callback);

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  glfwInitHint(GLFW_JOYSTICK_HAT_BUTTONS, false); // disable deprecated behavior
#endif
  if (!glfwInit())
  {
    throw std::runtime_error("Failed to initialize GLFW");
    //throw glfw::Error("Could not initialize GLFW");
  }

  glfwSetMonitorCallback(impl::monitor_callback);
  glfwSetJoystickCallback(impl::joystick_callback);

  return {};
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
bool raw_mouse_motion_supported() { return glfwRawMouseMotionSupported(); }
#endif

void set_clipboard_string(const char *content)
{
  glfwSetClipboardString(nullptr, content);
}

const char *get_clipboard_string() { return glfwGetClipboardString(nullptr); }

bool extension_supported(const char *extension_name)
{
  return glfwExtensionSupported(extension_name);
}

glproc get_proc_address(const char *proc_name)
{
  return glfwGetProcAddress(proc_name);
}

bool vulkan_supported() { return glfwVulkanSupported(); }

std::vector<const char *> get_required_instance_extensions()
{
  unsigned count;
  auto p_extension_names = glfwGetRequiredInstanceExtensions(&count);
  std::vector<const char *> extension_names;
  extension_names.reserve(count);
  for (unsigned int i = 0; i < count; ++i)
    extension_names.push_back(p_extension_names[i]);
  return extension_names;
}

double get_time() { return glfwGetTime(); }

void set_time(double time) { glfwSetTime(time); }

uint64_t get_timer_value() { return glfwGetTimerValue(); }

uint64_t get_timer_frequency() { return glfwGetTimerFrequency(); }

} // namespace glfw