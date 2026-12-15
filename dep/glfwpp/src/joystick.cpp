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
#include "glfw/joystick.hpp"

namespace glfw
{
bool joystick::is_present() const { return glfwJoystickPresent(_id); }

std::vector<float> joystick::get_axes() const
{
  int count;
  auto p_axes = glfwGetJoystickAxes(_id, &count);
  return {p_axes, p_axes + count};
}

std::vector<bool> joystick::get_buttons() const
{
  int count;
  auto p_buttons = glfwGetJoystickButtons(_id, &count);

  std::vector<bool> buttons;
  buttons.reserve(static_cast<std::vector<bool>::size_type>(count));
  for (int i = 0; i < count; ++i)
    buttons.push_back(p_buttons[i] != GLFW_RELEASE);

  return buttons;
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
std::vector<joystick_hat_state_bit> joystick::get_hats() const
{
  int count;
  auto p_hats = glfwGetJoystickHats(_id, &count);

  std::vector<joystick_hat_state_bit> hats;
  hats.reserve(to_size_type<joystick_hat_state_bit>(count));
  for (int i = 0; i < count; ++i)
    hats.push_back(static_cast<joystick_hat_state_bit>(p_hats[i]));
  return hats;
}
#endif

const char *joystick::get_name() const { return glfwGetJoystickName(_id); }

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
const char *joystick::get_guid() const { return glfwGetJoystickGUID(_id); }

void joystick::set_user_pointer(void *ptr)
{
  glfwSetJoystickUserPointer(_id, ptr);
}

void *joystick::get_user_pointer() const
{
  return glfwGetJoystickUserPointer(_id);
}

bool joystick::is_gamepad() const { return glfwJoystickIsGamepad(_id); }

const char *joystick::get_gamepad_name() const
{
  return glfwGetGamepadName(_id);
}

gamepad_state joystick::get_gamepad_state() const
{
  GLFWgamepadstate state;
  glfwGetGamepadState(_id, &state);

  gamepad_state result{};
  {
    int i = 0;
    for (auto &&button : result.buttons)
      button = state.buttons[i++] != GLFW_RELEASE;
  }
  {
    int i = 0;
    for (auto &&axis : result.axes)
      axis = state.axes[i++];
  }
  return result;
}
#endif

} // namespace glfw