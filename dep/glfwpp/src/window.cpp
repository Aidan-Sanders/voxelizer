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
#include "glfw/window.hpp"

namespace glfw
{

// clang-format off
void window_hints::apply() const
{
  glfwWindowHint(GLFW_RESIZABLE,                resizable);
  glfwWindowHint(GLFW_VISIBLE,                  visible);
  glfwWindowHint(GLFW_DECORATED,                decorated);
  glfwWindowHint(GLFW_FOCUSED,                  focused);
  glfwWindowHint(GLFW_AUTO_ICONIFY,             auto_iconify);
  glfwWindowHint(GLFW_FLOATING,                 floating);
  glfwWindowHint(GLFW_MAXIMIZED,                maximized);
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  glfwWindowHint(GLFW_CENTER_CURSOR,            center_cursor);
  glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER,  transparent_framebuffer);
  glfwWindowHint(GLFW_FOCUS_ON_SHOW,            focus_on_show);
  glfwWindowHint(GLFW_SCALE_TO_MONITOR,         scale_to_monitor);
#endif
  glfwWindowHint(GLFW_RED_BITS,                 red_bits);
  glfwWindowHint(GLFW_GREEN_BITS,               green_bits);
  glfwWindowHint(GLFW_BLUE_BITS,                blue_bits);
  glfwWindowHint(GLFW_ALPHA_BITS,               alpha_bits);
  glfwWindowHint(GLFW_DEPTH_BITS,               depth_bits);
  glfwWindowHint(GLFW_STENCIL_BITS,             stencil_bits);
  glfwWindowHint(GLFW_ACCUM_RED_BITS,           accum_red_bits);
  glfwWindowHint(GLFW_ACCUM_GREEN_BITS,         accum_green_bits);
  glfwWindowHint(GLFW_ACCUM_BLUE_BITS,          accum_blue_bits);
  glfwWindowHint(GLFW_ACCUM_ALPHA_BITS,         accum_alpha_bits);

  glfwWindowHint(GLFW_AUX_BUFFERS,              aux_buffers);
  glfwWindowHint(GLFW_SAMPLES,                  samples);
  glfwWindowHint(GLFW_REFRESH_RATE,             refresh_rate);
  glfwWindowHint(GLFW_STEREO,                   stereo);
  glfwWindowHint(GLFW_SRGB_CAPABLE,             srgb_capable);
  glfwWindowHint(GLFW_DOUBLEBUFFER,             double_buffer);

  glfwWindowHint(GLFW_CLIENT_API,               static_cast<int>(cli_api));
  glfwWindowHint(GLFW_CONTEXT_CREATION_API,     static_cast<int>(c_creation_api));
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,    c_version_major);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,    c_version_minor);
  glfwWindowHint(GLFW_CONTEXT_ROBUSTNESS,       static_cast<int>(c_robustness));
  glfwWindowHint(GLFW_CONTEXT_RELEASE_BEHAVIOR, static_cast<int>(c_release_behavior));
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,    gl_forward_compat);
  glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT,     gl_debug_context);
  glfwWindowHint(GLFW_OPENGL_PROFILE,           static_cast<int>(gl_profile));

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, cocoa_retina_framebuffer);
  glfwWindowHintString(GLFW_COCOA_FRAME_NAME,   cocoa_frame_name);
  glfwWindowHint(GLFW_COCOA_GRAPHICS_SWITCHING, cocoa_graphics_switching);
#endif

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
  glfwWindowHintString(GLFW_X11_CLASS_NAME,      x11_class_name);
  glfwWindowHintString(GLFW_X11_INSTANCE_NAME,   x11_instance_name);
#endif
}
// clang-format on

// glfw::cursor
cursor &cursor::operator=(cursor &&other) noexcept
{
  glfwDestroyCursor(static_cast<GLFWcursor *>(*this));
  static_cast<detail::owning_ptr<GLFWcursor> &>(*this) = std::move(other);
  return *this;
}

cursor::~cursor() noexcept
{
  glfwDestroyCursor(static_cast<GLFWcursor *>(*this));
}

cursor cursor::create_cursor(const image &img, int xhot, int yhot)
{
  return cursor{glfwCreateCursor(&img, xhot, yhot)};
}

cursor cursor::create_standard_cursor_arrow()
{
  return cursor{glfwCreateStandardCursor(GLFW_ARROW_CURSOR)};
}

cursor cursor::create_standard_cursor_ibeam()
{
  return cursor{glfwCreateStandardCursor(GLFW_IBEAM_CURSOR)};
}

cursor cursor::create_standard_cursor_crosshair()
{
  return cursor{glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR)};
}

cursor cursor::create_standard_cursor_hand()
{
  return cursor{glfwCreateStandardCursor(GLFW_HAND_CURSOR)};
}

cursor cursor::create_standard_cursor_horizontal_resize()
{
  return cursor{glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR)};
}

cursor cursor::create_standard_cursor_vertical_resize()
{
  return cursor{glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR)};
}

// glfw::key_code
const char *get_key_name(key_code::enum_type key)
{
  return glfwGetKeyName(key, 0);
}

const char *key_code::get_name() const { return glfwGetKeyName(_value, 0); }

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
int key_code::get_scan_code() const { return glfwGetKeyScancode(_value); }
#endif

// glfw::window
window::handle_container::handle_container(handle_container &&other) noexcept
: detail::owning_ptr<GLFWwindow>{std::move(other)}
{
  // NOTE: We use the fact that _handle is the first member of
  // class Window, which means that its address `this` is equal
  // to the address `this` of its containing Window object.
  // This is done to prevent HandleContainer from needing to have
  // a pointer to the enclosing Window class object.
  if (static_cast<GLFWwindow *>(*this))
    _set_pointer_from_handle(static_cast<GLFWwindow *>(*this),
                             reinterpret_cast<window *>(this));
}

window::handle_container &
window::handle_container::operator=(handle_container &&other) noexcept
{
  glfwDestroyWindow(static_cast<GLFWwindow *>(*this));
  static_cast<detail::owning_ptr<GLFWwindow> &>(*this) = std::move(other);
  // NOTE: as above.
  if (static_cast<GLFWwindow *>(*this))
    _set_pointer_from_handle(static_cast<GLFWwindow *>(*this),
                             reinterpret_cast<window *>(this));

  return *this;
}

window::handle_container::~handle_container() noexcept
{
  glfwDestroyWindow(static_cast<GLFWwindow *>(*this));
}

window &window::_get_wrapper_from_handle(GLFWwindow *handle)
{
  return *static_cast<window *>(glfwGetWindowUserPointer(handle));
}

void window::_set_pointer_from_handle(GLFWwindow *handle, window *ptr)
{
  glfwSetWindowUserPointer(handle, ptr);
}

void window::_pos_callback(GLFWwindow *wnd, int xpos, int ypos)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.pos_event(wrapper, xpos, ypos);
}

void window::_size_callback(GLFWwindow *wnd, int width, int height)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.size_event(wrapper, width, height);
}

void window::_close_callback(GLFWwindow *wnd)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.close_event(wrapper);
}

void window::_refresh_callback(GLFWwindow *wnd)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.refresh_event(wrapper);
}

void window::_focus_callback(GLFWwindow *wnd, int value)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.focus_event(wrapper, value);
}

void window::_iconify_callback(GLFWwindow *wnd, int value)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.iconify_event(wrapper, value);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void window::_maximize_callback(GLFWwindow *wnd, int value)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.maximize_event(wrapper, value);
}
#endif

void window::_framebuffer_size_callback(GLFWwindow *wnd, int width, int height)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.framebuffer_size_event(wrapper, width, height);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void window::_content_scale_callback(GLFWwindow *wnd, float xscale,
                                     float yscale)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.content_scale_event(wrapper, xscale, yscale);
}
#endif

void window::_key_callback(GLFWwindow *wnd, int key, int scan_code, int state,
                           int mods)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.key_event(wrapper, static_cast<key_code::enum_type>(key), scan_code,
                    static_cast<key_state>(state),
                    static_cast<modifier_key_bit>(mods));
}

void window::_char_callback(GLFWwindow *wnd, unsigned int code_point)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.char_event(wrapper, code_point);
}

void window::_mouse_button_callback(GLFWwindow *wnd, int button, int state,
                                    int mods)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.mouse_button_event(wrapper, static_cast<mouse_button>(button),
                             static_cast<mouse_button_state>(state),
                             static_cast<modifier_key_bit>(mods));
}

void window::_cursor_pos_callback(GLFWwindow *wnd, double xpos, double ypos)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.cursor_pos_event(wrapper, xpos, ypos);
}

void window::_cursor_enter_callback(GLFWwindow *wnd, int value)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.cursor_enter_event(wrapper, static_cast<bool>(value));
}

void window::_scroll_callback(GLFWwindow *wnd, double xoffset, double yoffset)
{
  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.scroll_event(wrapper, xoffset, yoffset);
}

void window::_drop_callback(GLFWwindow *wnd, int count, const char **p_paths)
{
  std::vector<const char *> paths;
  paths.reserve(to_size_type<const char *>(count));
  for (int i = 0; i < count; ++i)
    paths.emplace_back(p_paths[i]);

  window &wrapper = _get_wrapper_from_handle(wnd);
  wrapper.drop_event(wrapper, paths);
}

window::window(GLFWwindow *handle) : _handle{handle}, _user_ptr{}
{
  if (_handle)
  {
    _set_pointer_from_handle(_handle, this);

    glfwSetWindowPosCallback(_handle, _pos_callback);
    glfwSetWindowSizeCallback(_handle, _size_callback);
    glfwSetWindowCloseCallback(_handle, _close_callback);
    glfwSetWindowRefreshCallback(_handle, _refresh_callback);
    glfwSetWindowFocusCallback(_handle, _focus_callback);
    glfwSetWindowIconifyCallback(_handle, _iconify_callback);
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
    glfwSetWindowMaximizeCallback(_handle, _maximize_callback);
#endif
    glfwSetFramebufferSizeCallback(_handle, _framebuffer_size_callback);
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
    glfwSetWindowContentScaleCallback(_handle, _content_scale_callback);
#endif

    glfwSetKeyCallback(_handle, _key_callback);
    glfwSetCharCallback(_handle, _char_callback);
    glfwSetMouseButtonCallback(_handle, _mouse_button_callback);
    glfwSetCursorPosCallback(_handle, _cursor_pos_callback);
    glfwSetCursorEnterCallback(_handle, _cursor_enter_callback);
    glfwSetScrollCallback(_handle, _scroll_callback);
    glfwSetDropCallback(_handle, _drop_callback);
  }
}

bool window::should_close() const { return glfwWindowShouldClose(_handle); }

void window::set_should_close(bool value)
{
  glfwSetWindowShouldClose(_handle, value);
}

void window::set_title(const char *title)
{
  glfwSetWindowTitle(_handle, title);
}

void window::set_icon(const std::vector<image> &icon_candidates)
{
  glfwSetWindowIcon(_handle, static_cast<int>(icon_candidates.size()), icon_candidates.data());
}

std::tuple<int, int> window::get_pos() const
{
  int xpos, ypos;
  glfwGetWindowPos(_handle, &xpos, &ypos);
  return {xpos, ypos};
}

void window::set_pos(int xpos, int ypos)
{
  glfwSetWindowPos(_handle, xpos, ypos);
}

std::tuple<int, int> window::get_size() const
{
  int width, height;
  glfwGetWindowSize(_handle, &width, &height);
  return {width, height};
}

void window::set_size_limits(int min_width, int min_height, int max_width,
                             int max_height)
{
  glfwSetWindowSizeLimits(_handle, min_width, min_height, max_width,
                          max_height);
}

void window::set_aspect_ration(int numerator, int denominator)
{
  glfwSetWindowAspectRatio(_handle, numerator, denominator);
}

void window::set_size(int width, int height)
{
  glfwSetWindowSize(_handle, width, height);
}

std::tuple<int, int> window::get_framebuffer_size() const
{
  int width, height;
  glfwGetFramebufferSize(_handle, &width, &height);
  return {width, height};
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
std::tuple<float, float> window::get_content_scale() const
{
  float xscale, yscale;
  glfwGetWindowContentScale(_handle, &xscale, &yscale);
  return {xscale, yscale};
}

float window::get_opacity() const { return glfwGetWindowOpacity(_handle); }

void window::set_opacity(float opacity)
{
  glfwSetWindowOpacity(_handle, opacity);
}
#endif

void window::iconify() { glfwIconifyWindow(_handle); }

void window::restore() { glfwRestoreWindow(_handle); }

void window::maximize() { glfwMaximizeWindow(_handle); }

void window::show() { glfwShowWindow(_handle); }

void window::hide() { glfwHideWindow(_handle); }

void window::focus() { glfwFocusWindow(_handle); }

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void window::request_attention() { glfwRequestWindowAttention(_handle); }
#endif

monitor window::get_monitor() const
{
  return monitor{glfwGetWindowMonitor(_handle)};
}

void window::set_monitor(monitor mon, int xpos, int ypos, int width, int height,
                         int refresh_rate)
{
  glfwSetWindowMonitor(_handle, static_cast<GLFWmonitor *>(mon), xpos, ypos,
                       width, height, refresh_rate);
}

bool window::get_attrib_focused() const
{
  return glfwGetWindowAttrib(_handle, GLFW_FOCUSED);
}

bool window::get_attrib_iconified() const
{
  return glfwGetWindowAttrib(_handle, GLFW_ICONIFIED);
}

bool window::get_attrib_maximized() const
{
  return glfwGetWindowAttrib(_handle, GLFW_MAXIMIZED);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
bool window::get_attrib_hovered() const
{
  return glfwGetWindowAttrib(_handle, GLFW_HOVERED);
}
#endif

bool window::get_attrib_visible() const
{
  return glfwGetWindowAttrib(_handle, GLFW_VISIBLE);
}

bool window::get_attrib_resizable() const
{
  return glfwGetWindowAttrib(_handle, GLFW_RESIZABLE);
}

bool window::get_attrib_decorated() const
{
  return glfwGetWindowAttrib(_handle, GLFW_DECORATED);
}

bool window::get_attrib_auto_iconify() const
{
  return glfwGetWindowAttrib(_handle, GLFW_AUTO_ICONIFY);
}

bool window::get_attrib_floating() const
{
  return glfwGetWindowAttrib(_handle, GLFW_FLOATING);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
bool window::get_attrib_transparent_framebuffer() const
{
  return glfwGetWindowAttrib(_handle, GLFW_TRANSPARENT_FRAMEBUFFER);
}

bool window::get_attrib_focus_on_show() const
{
  return glfwGetWindowAttrib(_handle, GLFW_FOCUS_ON_SHOW);
}
#endif

client_api window::get_attrib_client_api() const
{
  return static_cast<client_api>(glfwGetWindowAttrib(_handle, GLFW_CLIENT_API));
}

context_creation_api window::get_attrib_context_creation_api() const
{
  return static_cast<context_creation_api>(
      glfwGetWindowAttrib(_handle, GLFW_CONTEXT_CREATION_API));
}

version window::get_attrib_context_version() const
{
  return {glfwGetWindowAttrib(_handle, GLFW_CONTEXT_VERSION_MAJOR),
          glfwGetWindowAttrib(_handle, GLFW_CONTEXT_VERSION_MINOR),
          glfwGetWindowAttrib(_handle, GLFW_CONTEXT_REVISION)};
}

bool window::get_attrib_opengl_forward_compat() const
{
  return glfwGetWindowAttrib(_handle, GLFW_OPENGL_FORWARD_COMPAT);
}

bool window::get_attrib_opengl_debug_context() const
{
  return glfwGetWindowAttrib(_handle, GLFW_OPENGL_DEBUG_CONTEXT);
}

opengl_profile window::get_attrib_opengl_profile() const
{
  return static_cast<opengl_profile>(
      glfwGetWindowAttrib(_handle, GLFW_OPENGL_PROFILE));
}

context_release_behavior window::get_attrib_context_release_behavior() const
{
  return static_cast<context_release_behavior>(
      glfwGetWindowAttrib(_handle, GLFW_CONTEXT_RELEASE_BEHAVIOR));
}

bool window::get_attrib_context_no_error() const
{
  return glfwGetWindowAttrib(_handle, GLFW_CONTEXT_NO_ERROR);
}

context_robustness window::get_attrib_context_robustness() const
{
  return static_cast<context_robustness>(
      glfwGetWindowAttrib(_handle, GLFW_CONTEXT_ROBUSTNESS));
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void window::set_attrib_decorated(bool value)
{
  glfwSetWindowAttrib(_handle, GLFW_DECORATED, value);
}

void window::set_attrib_resizable(bool value)
{
  glfwSetWindowAttrib(_handle, GLFW_RESIZABLE, value);
}

void window::set_attrib_floating(bool value)
{
  glfwSetWindowAttrib(_handle, GLFW_FLOATING, value);
}

void window::set_attrib_auto_iconify(bool value)
{
  glfwSetWindowAttrib(_handle, GLFW_AUTO_ICONIFY, value);
}

void window::set_attrib_focus_on_show(bool value)
{
  glfwSetWindowAttrib(_handle, GLFW_FOCUS_ON_SHOW, value);
}
#endif

void window::set_user_pointer(void *ptr) { _user_ptr = ptr; }

[[nodiscard]] void *window::get_user_pointer() const { return _user_ptr; }

void window::swap_buffers() { glfwSwapBuffers(_handle); }

cursor_mode window::get_input_mode_cursor() const
{
  return static_cast<cursor_mode>(glfwGetInputMode(_handle, GLFW_CURSOR));
}

bool window::get_input_mode_sticky_keys() const
{
  return glfwGetInputMode(_handle, GLFW_STICKY_KEYS);
}

bool window::get_input_mode_sticky_mouse_buttons() const
{
  return glfwGetInputMode(_handle, GLFW_STICKY_MOUSE_BUTTONS);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
bool window::get_input_mode_lock_key_mods() const
{
  return glfwGetInputMode(_handle, GLFW_LOCK_KEY_MODS);
}

bool window::get_input_mode_raw_mouse_motion() const
{
  return glfwGetInputMode(_handle, GLFW_RAW_MOUSE_MOTION);
}
#endif

void window::set_input_mode_cursor(cursor_mode mode)
{
  glfwSetInputMode(_handle, GLFW_CURSOR, static_cast<int>(mode));
}

void window::set_input_mode_sticky_keys(bool value)
{
  glfwSetInputMode(_handle, GLFW_STICKY_KEYS, value);
}

void window::set_input_mode_sticky_mouse_buttons(bool value)
{
  glfwSetInputMode(_handle, GLFW_STICKY_MOUSE_BUTTONS, value);
}

#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
void window::set_input_mode_lock_key_mods(bool value)
{
  glfwSetInputMode(_handle, GLFW_LOCK_KEY_MODS, value);
}

void window::set_input_mode_raw_mouse_motion(bool value)
{
  glfwSetInputMode(_handle, GLFW_RAW_MOUSE_MOTION, value);
}
#endif

bool window::get_key(key_code key) const
{
  return glfwGetKey(_handle, key) != GLFW_RELEASE;
}

bool window::get_mouse_button(mouse_button button) const
{
  return glfwGetMouseButton(_handle, static_cast<int>(button)) != GLFW_RELEASE;
}

std::tuple<double, double> window::get_cursor_pos() const
{
  double xpos, ypos;
  glfwGetCursorPos(_handle, &xpos, &ypos);
  return {xpos, ypos};
}

void window::set_cursor_pos(double xpos, double ypos)
{
  glfwSetCursorPos(_handle, xpos, ypos);
}

void window::set_cursor(const cursor &cur)
{
  glfwSetCursor(_handle, static_cast<GLFWcursor *>(cur));
}

} // namespace glfw