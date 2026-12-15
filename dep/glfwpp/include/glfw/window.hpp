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
#ifndef GLFWPP_WINDOW_HPP
#define GLFWPP_WINDOW_HPP

#include "event.hpp"
#include "helper.hpp"
#include "monitor.hpp"
#include "version.hpp"
#include <GLFW/glfw3.h>
#include <unordered_map>

// clang-format off
namespace glfw
{

// Constant representing "don't care" option.
inline constexpr int dont_care = GLFW_DONT_CARE;

// Enum representing different client APIs.
enum class client_api
{
  opengl = GLFW_OPENGL_API,
  opengl_es = GLFW_OPENGL_ES_API,
  none = GLFW_NO_API
};

// Enum representing different context creation APIs.
enum class context_creation_api
{
  native = GLFW_NATIVE_CONTEXT_API,
  egl = GLFW_EGL_CONTEXT_API,
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  os_mesa = GLFW_OSMESA_CONTEXT_API
#endif
};

// Enum representing context robustness options.
enum class context_robustness
{
  no_robustness = GLFW_NO_ROBUSTNESS,
  no_reset_notification = GLFW_NO_RESET_NOTIFICATION,
  lose_context_on_reset = GLFW_LOSE_CONTEXT_ON_RESET
};

// Enum representing context release behavior options.
enum class context_release_behavior
{
  any = GLFW_ANY_RELEASE_BEHAVIOR,
  flush = GLFW_RELEASE_BEHAVIOR_FLUSH,
  none = GLFW_RELEASE_BEHAVIOR_NONE
};

// Enum representing OpenGL profile options.
enum class opengl_profile
{
  any = GLFW_OPENGL_ANY_PROFILE,
  compat = GLFW_OPENGL_COMPAT_PROFILE,
  core = GLFW_OPENGL_CORE_PROFILE
};

struct window_hints
{
  bool resizable = true;
  bool visible = true;
  bool decorated = true;
  bool focused = true;
  bool auto_iconify = true;
  bool floating = false;
  bool maximized = false;
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  bool center_cursor = true;
  bool transparent_framebuffer = false;
  bool focus_on_show = true;
  bool scale_to_monitor = false;
#endif
  int red_bits = 8;
  int green_bits = 8;
  int blue_bits = 8;
  int alpha_bits = 8;
  int depth_bits = 24;
  int stencil_bits = 8;
  int accum_red_bits = 0;
  int accum_green_bits = 0;
  int accum_blue_bits = 0;
  int accum_alpha_bits = 0;

  int aux_buffers = 0;
  int samples = 0;
  int refresh_rate = dont_care;
  bool stereo = false;
  bool srgb_capable = false;
  bool double_buffer = true;

  client_api cli_api = client_api::opengl;
  context_creation_api c_creation_api = context_creation_api::native;
  int c_version_major = 1;
  int c_version_minor = 0;
  context_robustness c_robustness = context_robustness::no_robustness;
  context_release_behavior c_release_behavior = context_release_behavior::any;
  bool gl_forward_compat = false;
  bool gl_debug_context = false;
  opengl_profile gl_profile = opengl_profile::any;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  bool cocoa_retina_framebuffer = true;
  const char *cocoa_frame_name = "";
  bool cocoa_graphics_switching = false;
#endif

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  const char *x11_class_name = "";
  const char *x11_instance_name = "";
#endif

  void
  apply() const;
};

using image = GLFWimage;

// Represents a GLFW cursor and manages its ownership using owning_ptr.
class cursor : public detail::owning_ptr<GLFWcursor>
{
public:
  // Inherit constructors from owning_ptr.
  using detail::owning_ptr<GLFWcursor>::owning_ptr;

  // Default constructor.
  cursor() noexcept = default;

  // Move constructor.
  cursor(cursor &&) noexcept = default;

  // Move assignment operator.
  cursor &
  operator=(cursor &&other) noexcept;

  // Destructor.
  ~cursor() noexcept;

  // Creates a custom cursor from the provided image and hotspots.
  [[nodiscard]] static cursor
  create_cursor(const image &img, int xhot, int yhot);

  // Creates a standard arrow cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_arrow();

  // Creates a standard I-beam cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_ibeam();

  // Creates a standard crosshair cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_crosshair();

  // Creates a standard hand cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_hand();

  // Creates a standard horizontal resize cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_horizontal_resize();

  // Creates a standard vertical resize cursor.
  [[nodiscard]] static cursor
  create_standard_cursor_vertical_resize();
};

enum class cursor_mode
{
  normal = GLFW_CURSOR_NORMAL,
  disabled = GLFW_CURSOR_DISABLED,
  hidden = GLFW_CURSOR_HIDDEN
};

// Class representing key codes and providing constants for common keys.
class key_code
{
public:
  // Enum values representing common keys.
  enum
  {
    unknown = GLFW_KEY_UNKNOWN,
    space = GLFW_KEY_SPACE,
    apostrophe = GLFW_KEY_APOSTROPHE,
    comma = GLFW_KEY_COMMA,
    minus = GLFW_KEY_MINUS,
    period = GLFW_KEY_PERIOD,
    slash = GLFW_KEY_SLASH,
    zero = GLFW_KEY_0,
    one = GLFW_KEY_1,
    two = GLFW_KEY_2,
    three = GLFW_KEY_3,
    four = GLFW_KEY_4,
    five = GLFW_KEY_5,
    six = GLFW_KEY_6,
    seven = GLFW_KEY_7,
    eight = GLFW_KEY_8,
    nine = GLFW_KEY_9,
    semicolon = GLFW_KEY_SEMICOLON,
    equal = GLFW_KEY_EQUAL,
    a = GLFW_KEY_A,
    b = GLFW_KEY_B,
    c = GLFW_KEY_C,
    d = GLFW_KEY_D,
    e = GLFW_KEY_E,
    f = GLFW_KEY_F,
    g = GLFW_KEY_G,
    h = GLFW_KEY_H,
    i = GLFW_KEY_I,
    j = GLFW_KEY_J,
    k = GLFW_KEY_K,
    l = GLFW_KEY_L,
    m = GLFW_KEY_M,
    n = GLFW_KEY_N,
    o = GLFW_KEY_O,
    p = GLFW_KEY_P,
    q = GLFW_KEY_Q,
    r = GLFW_KEY_R,
    s = GLFW_KEY_S,
    t = GLFW_KEY_T,
    u = GLFW_KEY_U,
    v = GLFW_KEY_V,
    w = GLFW_KEY_W,
    x = GLFW_KEY_X,
    y = GLFW_KEY_Y,
    z = GLFW_KEY_Z,
    left_bracket = GLFW_KEY_LEFT_BRACKET,
    backslash = GLFW_KEY_BACKSLASH,
    right_bracket = GLFW_KEY_RIGHT_BRACKET,
    grave_accent = GLFW_KEY_GRAVE_ACCENT,
    world1 = GLFW_KEY_WORLD_1,
    world2 = GLFW_KEY_WORLD_2,
    escape = GLFW_KEY_ESCAPE,
    enter = GLFW_KEY_ENTER,
    tab = GLFW_KEY_TAB,
    backspace = GLFW_KEY_BACKSPACE,
    insert = GLFW_KEY_INSERT,
    del = GLFW_KEY_DELETE,
    right = GLFW_KEY_RIGHT,
    left = GLFW_KEY_LEFT,
    down = GLFW_KEY_DOWN,
    up = GLFW_KEY_UP,
    page_up = GLFW_KEY_PAGE_UP,
    page_down = GLFW_KEY_PAGE_DOWN,
    home = GLFW_KEY_HOME,
    end = GLFW_KEY_END,
    caps_lock = GLFW_KEY_CAPS_LOCK,
    scroll_lock = GLFW_KEY_SCROLL_LOCK,
    num_lock = GLFW_KEY_NUM_LOCK,
    print_screen = GLFW_KEY_PRINT_SCREEN,
    pause = GLFW_KEY_PAUSE,
    f1 = GLFW_KEY_F1,
    f2 = GLFW_KEY_F2,
    f3 = GLFW_KEY_F3,
    f4 = GLFW_KEY_F4,
    f5 = GLFW_KEY_F5,
    f6 = GLFW_KEY_F6,
    f7 = GLFW_KEY_F7,
    f8 = GLFW_KEY_F8,
    f9 = GLFW_KEY_F9,
    f10 = GLFW_KEY_F10,
    f11 = GLFW_KEY_F11,
    f12 = GLFW_KEY_F12,
    f13 = GLFW_KEY_F13,
    f14 = GLFW_KEY_F14,
    f15 = GLFW_KEY_F15,
    f16 = GLFW_KEY_F16,
    f17 = GLFW_KEY_F17,
    f18 = GLFW_KEY_F18,
    f19 = GLFW_KEY_F19,
    f20 = GLFW_KEY_F20,
    f21 = GLFW_KEY_F21,
    f22 = GLFW_KEY_F22,
    f23 = GLFW_KEY_F23,
    f24 = GLFW_KEY_F24,
    f25 = GLFW_KEY_F25,
    keypad0 = GLFW_KEY_KP_0,
    keypad1 = GLFW_KEY_KP_1,
    keypad2 = GLFW_KEY_KP_2,
    keypad3 = GLFW_KEY_KP_3,
    keypad4 = GLFW_KEY_KP_4,
    keypad5 = GLFW_KEY_KP_5,
    keypad6 = GLFW_KEY_KP_6,
    keypad7 = GLFW_KEY_KP_7,
    keypad8 = GLFW_KEY_KP_8,
    keypad9 = GLFW_KEY_KP_9,
    keypad_decimal = GLFW_KEY_KP_DECIMAL,
    keypad_divide = GLFW_KEY_KP_DIVIDE,
    keypad_multiply = GLFW_KEY_KP_MULTIPLY,
    keypad_subtract = GLFW_KEY_KP_SUBTRACT,
    keypad_add = GLFW_KEY_KP_ADD,
    keypad_enter = GLFW_KEY_KP_ENTER,
    keypad_equal = GLFW_KEY_KP_EQUAL,
    left_shift = GLFW_KEY_LEFT_SHIFT,
    left_control = GLFW_KEY_LEFT_CONTROL,
    left_alt = GLFW_KEY_LEFT_ALT,
    left_super = GLFW_KEY_LEFT_SUPER,
    right_shift = GLFW_KEY_RIGHT_SHIFT,
    right_control = GLFW_KEY_RIGHT_CONTROL,
    right_alt = GLFW_KEY_RIGHT_ALT,
    right_super = GLFW_KEY_RIGHT_SUPER,
    menu = GLFW_KEY_MENU,
    max_value = GLFW_KEY_LAST
  };

private:
  // Allowing Window class to access private members.
  friend class window;

public:
  // Using enum_type for key code representation.
  using enum_type = decltype(unknown);

  // Actual key code value.
  enum_type _value;

  // Default constructor.
  key_code() = default;

  // Constructor with a specified value.
  constexpr key_code(enum_type value) : _value{value} {}

  // Copy constructor.
  key_code(const key_code &) = default;

  // Copy assignment operator.
  key_code &
  operator=(const key_code &) = default;

  // Conversion operator to enum_type.
  operator enum_type() const { return _value; }

  // Explicitly deleting conversion operator to bool.
  explicit operator bool() = delete;

public:
  // Function to get the name of a key.
  friend const char* get_key_name(enum_type key);

  // Function to get the name of the current key.
  [[nodiscard]] const char* get_name() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Function to get the scan code of the current key.
  [[nodiscard]] int
  get_scan_code() const;

#endif
};

// Function to get the name of a key from its key code.
[[nodiscard]] inline const char *get_key_name(key_code::enum_type);

// Function to get the name of a key from its scancode.
[[nodiscard]] inline const char *
get_key_name(int scancode)
{
  return glfwGetKeyName(key_code::unknown, scancode);
}

// Enum representing modifier key bits.
enum class modifier_key_bit
{
  shift = GLFW_MOD_SHIFT,
  control = GLFW_MOD_CONTROL,
  alt = GLFW_MOD_ALT,
  super = GLFW_MOD_SUPER,
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  caps_lock = GLFW_MOD_CAPS_LOCK,
  num_lock = GLFW_MOD_NUM_LOCK
#endif
};

// Enabling bitwise operations for modifier_key_bit enum.
GLFWPP_ENUM_FLAGS_OPERATORS(modifier_key_bit)

// Enum representing mouse buttons.
enum class mouse_button
{
  one = GLFW_MOUSE_BUTTON_1,
  two = GLFW_MOUSE_BUTTON_2,
  three = GLFW_MOUSE_BUTTON_3,
  four = GLFW_MOUSE_BUTTON_4,
  five = GLFW_MOUSE_BUTTON_5,
  six = GLFW_MOUSE_BUTTON_6,
  seven = GLFW_MOUSE_BUTTON_7,
  eight = GLFW_MOUSE_BUTTON_8,
  left = GLFW_MOUSE_BUTTON_LEFT,
  right = GLFW_MOUSE_BUTTON_RIGHT,
  middle = GLFW_MOUSE_BUTTON_MIDDLE,
  max_value = GLFW_MOUSE_BUTTON_LAST
};

// Enum representing the state of a key.
enum class key_state
{
  press = GLFW_PRESS,
  release = GLFW_RELEASE,
  repeat = GLFW_REPEAT
};

// Enum representing the state of a mouse button.
enum class mouse_button_state
{
  press = GLFW_PRESS,
  release = GLFW_RELEASE
};

// The main window class that encapsulates GLFW window functionality.
class window
{
private:
  // Container class for managing the GLFW window handle.
  class handle_container : public detail::owning_ptr<GLFWwindow>
  {
  public:
    using detail::owning_ptr<GLFWwindow>::owning_ptr;

    // Move constructor for handle_container.
    handle_container(handle_container &&other) noexcept;

    // Move assignment operator for handle_container.
    handle_container &
    operator=(handle_container &&other) noexcept;

    // Destructor for handle_container.
    ~handle_container() noexcept;

  } _handle;

  // Pointer to user-defined data.
  detail::owning_ptr<void> _user_ptr;

public:
  // Event triggered when the window position changes.
  event<window &, int, int> pos_event;

  // Event triggered when the window size changes.
  event<window &, int, int> size_event;

  // Event triggered when the window is requested to close.
  event<window &> close_event;

  // Event triggered when the window needs to be redrawn.
  event<window &> refresh_event;

  // Event triggered when the window gains or loses focus.
  event<window &, bool> focus_event;

  // Event triggered when the window is iconified or restored.
  event<window &, bool> iconify_event;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  // Event triggered when the window is maximized or restored.
  event<window &, bool> maximize_event;
#endif

  // Event triggered when the framebuffer size changes.
  event<window &, int, int> framebuffer_size_event;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  // Event triggered when the content scale of the window changes.
  event<window &, float, float> content_scale_event;
#endif

private:
  // Retrieves the window wrapper from the GLFW window handle.
  static window &
  _get_wrapper_from_handle(GLFWwindow *handle);

  // Sets the pointer from the GLFW window handle to the window wrapper.
  static void
  _set_pointer_from_handle(GLFWwindow *handle, window *ptr);

  // GLFW callback for window position changes.
  static void
  _pos_callback(GLFWwindow *wnd, int xpos, int ypos);

  // GLFW callback for window size changes.
  static void
  _size_callback(GLFWwindow *wnd, int width, int height);

  // GLFW callback for window close events.
  static void
  _close_callback(GLFWwindow *wnd);

  // GLFW callback for window refresh events.
  static void
  _refresh_callback(GLFWwindow *wnd);

  // GLFW callback for window focus events.
  static void
  _focus_callback(GLFWwindow *wnd, int value);

  // GLFW callback for window iconify events.
  static void
  _iconify_callback(GLFWwindow *wnd, int value);

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // GLFW callback for window maximize events.
  static void
  _maximize_callback(GLFWwindow *wnd, int value);

#endif

  // GLFW callback for framebuffer size changes.
  static void
  _framebuffer_size_callback(GLFWwindow *wnd, int width, int height);

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // GLFW callback for window content scale changes.
  static void
  _content_scale_callback(GLFWwindow *wnd, float xscale, float yscale);

#endif

public:
  // Event triggered for key-related events.
  event<window &, key_code, int, key_state, modifier_key_bit> key_event;

  // Event triggered for character input events.
  event<window &, unsigned int> char_event;

  // Event triggered for mouse button events.
  event<window &, mouse_button, mouse_button_state, modifier_key_bit>
      mouse_button_event;

  // Event triggered for cursor position events.
  event<window &, double, double> cursor_pos_event;

  // Event triggered for cursor enter/leave events.
  event<window &, bool> cursor_enter_event;

  // Event triggered for scroll events.
  event<window &, double, double> scroll_event;

  // Event triggered for drop file events.
  event<window &, std::vector<const char *>> drop_event;

private:
  // Callback function for key events.
  static void
  _key_callback(GLFWwindow *wnd, int key, int scan_code, int state, int mods);

  // Callback function for character input events.
  static void
  _char_callback(GLFWwindow *wnd, unsigned int code_point);

  // Callback function for mouse button events.
  static void
  _mouse_button_callback(GLFWwindow *wnd, int button, int state, int mods);

  // Callback function for cursor position events.
  static void
  _cursor_pos_callback(GLFWwindow *wnd, double xpos, double ypos);

  // Callback function for cursor enter/leave events.
  static void
  _cursor_enter_callback(GLFWwindow *wnd, int value);

  // Callback function for scroll events.
  static void
  _scroll_callback(GLFWwindow *wnd, double xoffset, double yoffset);

  // Callback function for drop file events.
  static void
  _drop_callback(GLFWwindow *wnd, int count, const char **p_paths);

public:
  // Default constructor for window.
  explicit window() noexcept = default;

  // Constructor that takes a nullptr.
  explicit window(std::nullptr_t) noexcept : window{} {}

  // Takes ownership of an existing GLFW window handle.
  // This constructor is marked as explicit to avoid unintentional conversions.
  // Usage: window myWindow{glfwCreateWindow(...)};
  explicit window(GLFWwindow *handle);

  // Constructor for creating a new GLFW window.
  // Retains ownership.
  window(int width_, int height_, const char *title_,
         const monitor *monitor_ = nullptr, const window *share_ = nullptr)
      : window{glfwCreateWindow(
            width_, height_, title_,
            monitor_ ? static_cast<GLFWmonitor *>(*monitor_) : nullptr,
            share_ ? static_cast<GLFWwindow *>(share_->_handle) : nullptr)}
  {
  }

  // Copy constructor is deleted to prevent unintended copying of GLFW window
  // handles.
  window(const window &) = delete;

  // Copy assignment operator is deleted to prevent unintended copying of GLFW
  // window handles.
  window &
  operator=(const window &) = delete;

  // Move constructor for window.
  window(window &&other) noexcept = default;

  // Move assignment operator for window.
  window &
  operator=(window &&other) noexcept = default;

  // Conversion operator to GLFW window handle.
  // Retains ownership.
  operator GLFWwindow *() const
  {
    return _handle;
  }

  // This conversion operator is marked as explicit to avoid unintentional
  // boolean conversions.
  explicit operator bool() const = delete;

  // Check if the window should close.
  [[nodiscard]] bool
  should_close() const;

  // Set the should close flag for the window.
  void
  set_should_close(bool value);

  // Set the title of the window.
  void
  set_title(const char *title);

  // Set the icon for the window.
  void
  set_icon(const std::vector<image> &icon_candidates);

  // Get the position of the window.
  [[nodiscard]] std::tuple<int, int>
  get_pos() const;

  // Set the position of the window.
  void
  set_pos(int xpos, int ypos);

  // Get the size of the window.
  [[nodiscard]] std::tuple<int, int>
  get_size() const;

  // Set size limits for the window.
  void
  set_size_limits(int min_width, int min_height, int max_width, int max_height);

  // Set the aspect ratio for the window.
  void
  set_aspect_ration(int numerator, int denominator);

  // Set the size of the window.
  void
  set_size(int width, int height);

  // Get the size of the framebuffer of the window.
  [[nodiscard]] std::tuple<int, int>
  get_framebuffer_size() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Get the content scale of the window.
  [[nodiscard]] std::tuple<float, float>
  get_content_scale() const;

  // Get the opacity of the window.
  [[nodiscard]] float
  get_opacity() const;

  // Set the opacity of the window.
  void
  set_opacity(float opacity);

#endif

  // Iconify (minimize) the window.
  void
  iconify();

  // Restore the window from iconified or maximized state.
  void
  restore();

  // Maximize the window.
  void
  maximize();

  // Show the window.
  void
  show();

  // Hide the window.
  void
  hide();

  // Focus the window.
  void
  focus();

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Request attention for the window (e.g., flashing taskbar item).
  void
  request_attention();

#endif

  // Get the monitor associated with the window.
  [[nodiscard]] monitor
  get_monitor() const;

  // Set the monitor and position of the window.
  void
  set_monitor(monitor monitor_, int xpos_, int ypos_, int width_, int height_,
              int refresh_rate_);

  // Check if the window has focus.
  [[nodiscard]] bool
  get_attrib_focused() const;

  // Check if the window is iconified (minimized).
  [[nodiscard]] bool
  get_attrib_iconified() const;

  // Check if the window is maximized.
  [[nodiscard]] bool
  get_attrib_maximized() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Check if the window is hovered.
  [[nodiscard]] bool
  get_attrib_hovered() const;

#endif

  // Check if the window is visible.
  [[nodiscard]] bool
  get_attrib_visible() const;

  // Check if the window is resizable.
  [[nodiscard]] bool
  get_attrib_resizable() const;

  // Check if the window is decorated (has a title bar, borders, etc.).
  [[nodiscard]] bool
  get_attrib_decorated() const;

  // Check if the window will auto-iconify.
  [[nodiscard]] bool
  get_attrib_auto_iconify() const;

  // Check if the window is floating (always-on-top).
  [[nodiscard]] bool
  get_attrib_floating() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Check if the window has a transparent framebuffer.
  [[nodiscard]] bool
  get_attrib_transparent_framebuffer() const;

  // Check if the window should focus on show.
  [[nodiscard]] bool
  get_attrib_focus_on_show() const;

#endif

  // Get the client API used by the window.
  [[nodiscard]] client_api
  get_attrib_client_api() const;

  // Get the context creation API used by the window.
  [[nodiscard]] context_creation_api
  get_attrib_context_creation_api() const;

  // Get the context version used by the window.
  [[nodiscard]] version
  get_attrib_context_version() const;

  // Check if OpenGL forward compatibility is enabled.
  [[nodiscard]] bool
  get_attrib_opengl_forward_compat() const;

  // Check if an OpenGL debug context is requested.
  [[nodiscard]] bool
  get_attrib_opengl_debug_context() const;

  // Get the OpenGL profile used by the window.
  [[nodiscard]] opengl_profile
  get_attrib_opengl_profile() const;

  // Get the context release behavior.
  [[nodiscard]] context_release_behavior
  get_attrib_context_release_behavior() const;

  // Check if the window has a context with no error reporting.
  [[nodiscard]] bool
  get_attrib_context_no_error() const;

  // Get the context robustness strategy.
  [[nodiscard]] context_robustness
  get_attrib_context_robustness() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Set whether the window should have decorations (title bar, borders, etc.).
  void
  set_attrib_decorated(bool value_);

  // Set whether the window is resizable by the user.
  void
  set_attrib_resizable(bool value_);

  // Set whether the window is floating (always-on-top).
  void
  set_attrib_floating(bool value_);

  // Set whether the window should auto-iconify.
  void
  set_attrib_auto_iconify(bool value_);

  // Set whether the window should focus on show.
  void
  set_attrib_focus_on_show(bool value_);

#endif

  // Set a user-defined pointer associated with the window.
  void
  set_user_pointer(void *ptr);

  // Get the user-defined pointer associated with the window.
  [[nodiscard]] void *
  get_user_pointer() const;

  // Swap the front and back buffers.
  void
  swap_buffers();

  // Make the context of the window current for rendering.
  friend void
  make_context_current(const window &wnd)
  {
    glfwMakeContextCurrent(wnd._handle);
  }

  // Get the window wrapper associated with the current rendering context.
  [[nodiscard]] friend window &
  get_current_context()
  {
    return _get_wrapper_from_handle(glfwGetCurrentContext());
  }

  // Get the cursor mode of the window.
  [[nodiscard]] cursor_mode
  get_input_mode_cursor() const;

  // Check if sticky keys are enabled for the window.
  [[nodiscard]] bool
  get_input_mode_sticky_keys() const;

  // Check if sticky mouse buttons are enabled for the window.
  [[nodiscard]] bool
  get_input_mode_sticky_mouse_buttons() const;

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Check if lock key mods is enabled for the window.
  [[nodiscard]] bool
  get_input_mode_lock_key_mods() const;

  // Check if raw mouse motion is enabled for the window.
  [[nodiscard]] bool
  get_input_mode_raw_mouse_motion() const;

#endif

  // Set the cursor mode of the window.
  void
  set_input_mode_cursor(cursor_mode mode);

  // Enable or disable sticky keys for the window.
  void
  set_input_mode_sticky_keys(bool value);

  // Enable or disable sticky mouse buttons for the window.
  void
  set_input_mode_sticky_mouse_buttons(bool value);

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3

  // Enable or disable lock key mods for the window.
  void
  set_input_mode_lock_key_mods(bool value);

  // Enable or disable raw mouse motion for the window.
  void
  set_input_mode_raw_mouse_motion(bool value);

#endif

  // Check if a specific key is pressed.
  [[nodiscard]] bool
  get_key(key_code key) const;

  // Check if a specific mouse button is pressed.
  [[nodiscard]] bool
  get_mouse_button(mouse_button button) const;

  // Get the current cursor position in window coordinates.
  [[nodiscard]] std::tuple<double, double>
  get_cursor_pos() const;

  // Set the cursor position in window coordinates.
  void
  set_cursor_pos(double xpos, double ypos);

  // Set the cursor image for the window.
  void
  set_cursor(const cursor &cur);
};

// Make the OpenGL or OpenGL ES context of the specified window current for
// rendering.
inline void
make_context_current(const window &window_);

// Get the window wrapper associated with the current rendering context.
[[nodiscard]] inline window &
get_current_context();

// Set the swap interval for the current OpenGL or OpenGL ES context.
inline void
swap_interval(int interval)
{
  glfwSwapInterval(interval);
}

} // namespace glfw

#endif // GLFWPP_WINDOW_HPP
