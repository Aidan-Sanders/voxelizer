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
#include "glfw/monitor.hpp"

namespace glfw
{
std::tuple<int, int> monitor::get_pos() const
{
  int x, y;
  glfwGetMonitorPos(_handle, &x, &y);
  return {x, y};
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
std::tuple<int, int, int, int> monitor::get_work_area() const
{
  int xpos, ypos, width, height;
  glfwGetMonitorWorkarea(_handle, &xpos, &ypos, &width, &height);
  return {xpos, ypos, width, height};
}
#endif

std::tuple<int, int> monitor::get_physical_size() const
{
  int width_millimeters, height_millimeters;
  glfwGetMonitorPhysicalSize(_handle, &width_millimeters, &height_millimeters);
  return {width_millimeters, height_millimeters};
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
std::tuple<float, float> monitor::get_content_scale() const
{
  float xscale, yscale;
  glfwGetMonitorContentScale(_handle, &xscale, &yscale);
  return {xscale, yscale};
}
#endif

const char *monitor::get_name() const { return glfwGetMonitorName(_handle); }

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void monitor::set_user_pointer(void *ptr)
{
  glfwSetMonitorUserPointer(_handle, ptr);
}

void *monitor::get_user_pointer() const
{
  return glfwGetMonitorUserPointer(_handle);
}
#endif

std::vector<video_mode> monitor::get_video_modes() const
{
  int count;
  auto p_modes = glfwGetVideoModes(_handle, &count);

  std::vector<video_mode> modes;
  modes.reserve(to_size_type<video_mode>(count));

  for (int i = 0; i < count; ++i)
    modes.push_back(p_modes[i]);

  return modes;
}

video_mode monitor::get_video_mode() const
{
  return *glfwGetVideoMode(_handle);
}

void monitor::set_gamma(float gamma) { glfwSetGamma(_handle, gamma); }

gamma_ramp monitor::get_gamma_ramp() const
{
  return *glfwGetGammaRamp(_handle);
}

void monitor::set_gamma_ramp(const gamma_ramp &ramp)
{
  glfwSetGammaRamp(_handle, &ramp);
}

std::vector<monitor> get_monitors()
{
  int count;
  auto p_monitors = glfwGetMonitors(&count);

  std::vector<monitor> monitors;
  monitors.reserve(to_size_type<monitor>(count));
  for (int i = 0; i < count; ++i)
    monitors.emplace_back(p_monitors[i]);
  return monitors;
}

monitor get_primary_monitor() { return monitor{glfwGetPrimaryMonitor()}; }

} // namespace glfw