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
#ifndef GLFWPP_JOYSTICK_HPP
#define GLFWPP_JOYSTICK_HPP

#include "event.hpp"
#include "helper.hpp"
#include <GLFW/glfw3.h>
#include <vector>

namespace glfw
{

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

// Structure representing the state of a gamepad
struct gamepad_state
{
  // Array representing the state of gamepad buttons
  bool buttons[15];
  // Array representing the state of gamepad axes
  float axes[6];
};

#endif

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

// Enum class representing different axes on a gamepad
enum class gamepad_axis
{
  left_x = GLFW_GAMEPAD_AXIS_LEFT_X,
  left_y = GLFW_GAMEPAD_AXIS_LEFT_Y,
  right_x = GLFW_GAMEPAD_AXIS_RIGHT_X,
  right_y = GLFW_GAMEPAD_AXIS_RIGHT_Y,
  left_trigger = GLFW_GAMEPAD_AXIS_LEFT_TRIGGER,
  right_trigger = GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER,
  max_value = GLFW_GAMEPAD_AXIS_LAST
};

#endif

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

// Enum class representing different buttons on a gamepad
enum class gamepad_button
{
  a = GLFW_GAMEPAD_BUTTON_A,
  b = GLFW_GAMEPAD_BUTTON_B,
  x = GLFW_GAMEPAD_BUTTON_X,
  y = GLFW_GAMEPAD_BUTTON_Y,
  left_bumper = GLFW_GAMEPAD_BUTTON_LEFT_BUMPER,
  right_bumper = GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER,
  back = GLFW_GAMEPAD_BUTTON_BACK,
  start = GLFW_GAMEPAD_BUTTON_START,
  guide = GLFW_GAMEPAD_BUTTON_GUIDE,
  left_thumb = GLFW_GAMEPAD_BUTTON_LEFT_THUMB,
  right_thumb = GLFW_GAMEPAD_BUTTON_RIGHT_THUMB,
  dpad_up = GLFW_GAMEPAD_BUTTON_DPAD_UP,
  dpad_right = GLFW_GAMEPAD_BUTTON_DPAD_RIGHT,
  dpad_down = GLFW_GAMEPAD_BUTTON_DPAD_DOWN,
  dpad_left = GLFW_GAMEPAD_BUTTON_DPAD_LEFT,
  cross = GLFW_GAMEPAD_BUTTON_CROSS,
  circle = GLFW_GAMEPAD_BUTTON_CIRCLE,
  square = GLFW_GAMEPAD_BUTTON_SQUARE,
  triangle = GLFW_GAMEPAD_BUTTON_TRIANGLE,
  max_value = GLFW_GAMEPAD_BUTTON_LAST
};

#endif

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

// Enum class representing different states of a joystick hat
enum class joystick_hat_state_bit
{
  centered = GLFW_HAT_CENTERED,
  up = GLFW_HAT_UP,
  right = GLFW_HAT_RIGHT,
  down = GLFW_HAT_DOWN,
  left = GLFW_HAT_LEFT,
  right_up = GLFW_HAT_RIGHT_UP,
  right_down = GLFW_HAT_RIGHT_DOWN,
  left_up = GLFW_HAT_LEFT_UP,
  left_down = GLFW_HAT_LEFT_DOWN
};

GLFWPP_ENUM_FLAGS_OPERATORS(joystick_hat_state_bit)

#endif

// Enum class representing joystick connection/disconnection events
enum class joystick_event
{
  connected = GLFW_CONNECTED,
  disconnected = GLFW_DISCONNECTED,
};

// Class representing a joystick
class joystick
{
public:
  // Enumerated joystick IDs
  enum
  {
    joystick1 = GLFW_JOYSTICK_1,
    joystick2 = GLFW_JOYSTICK_2,
    joystick3 = GLFW_JOYSTICK_3,
    joystick4 = GLFW_JOYSTICK_4,
    joystick5 = GLFW_JOYSTICK_5,
    joystick6 = GLFW_JOYSTICK_6,
    joystick7 = GLFW_JOYSTICK_7,
    joystick8 = GLFW_JOYSTICK_8,
    joystick9 = GLFW_JOYSTICK_9,
    joystick10 = GLFW_JOYSTICK_10,
    joystick11 = GLFW_JOYSTICK_11,
    joystick12 = GLFW_JOYSTICK_12,
    joystick13 = GLFW_JOYSTICK_13,
    joystick14 = GLFW_JOYSTICK_14,
    joystick15 = GLFW_JOYSTICK_15,
    joystick16 = GLFW_JOYSTICK_16,
  };

private:
  using enum_type = decltype(joystick1);
  enum_type _id;

public:
  // Default constructor
  joystick() = default;

  // Constructor taking a joystick ID
  constexpr joystick(enum_type jid_) : _id{jid_} {}

  // Copy constructor and copy assignment are default
  joystick(const joystick &) = default;
  joystick &operator=(const joystick &) = default;

  // Conversion operator to get the underlying joystick ID
  operator enum_type() const { return _id; }

  // Explicitly delete the conversion to bool to avoid unintended conversions
  explicit operator bool() = delete;

public:
  // Function to check if the joystick is present
  [[nodiscard]] bool is_present() const;

  // Function to get the axes values of the joystick
  [[nodiscard]] std::vector<float> get_axes() const;

  // Function to get the state of buttons on the joystick
  [[nodiscard]] std::vector<bool> get_buttons() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  // Function to get the state of the hats on the joystick
  [[nodiscard]] std::vector<joystick_hat_state_bit> get_hats() const;
#endif

  // Function to get the name of the joystick
  [[nodiscard]] const char *get_name() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  // Function to get the GUID of the joystick
  [[nodiscard]] const char *get_guid() const;

  // Function to set the user pointer associated with the joystick
  void set_user_pointer(void *ptr);

  // Function to get the user pointer associated with the joystick
  [[nodiscard]] void *get_user_pointer() const;

  // Function to check if the joystick is recognized as a gamepad
  [[nodiscard]] bool is_gamepad() const;

  // Function to get the name of the gamepad
  [[nodiscard]] const char *get_gamepad_name() const;

  // Function to get the state of the gamepad
  [[nodiscard]] gamepad_state get_gamepad_state() const;
#endif
};

// Event for joystick connection/disconnection
inline event<joystick, joystick_event> _joystick_event;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

// Function to update gamepad mappings
[[nodiscard]] inline bool update_gamepad_mappings(const char *str)
{
  return glfwUpdateGamepadMappings(str);
}

#endif

} // namespace glfw

#endif // GLFWPP_JOYSTICK_HPP