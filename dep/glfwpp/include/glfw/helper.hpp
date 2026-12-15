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
#ifndef GLFWPP_HELPER_HPP
#define GLFWPP_HELPER_HPP

#include <vector>
#include <type_traits>
#include <utility>
#include <stdexcept>

template <typename T>
constexpr typename std::vector<T>::size_type to_size_type(int value)
{
  if (value < 0)
    throw std::runtime_error("Negative count cannot be converted to vector size_type");
  return static_cast<typename std::vector<T>::size_type>(value);
}

#define GLFWPP_ENUM_FLAGS_OPERATORS(Enum)                                      \
  inline std::underlying_type_t<Enum> operator~(Enum lhs)                      \
  {                                                                            \
    return ~static_cast<std::underlying_type_t<Enum>>(lhs);                    \
  }                                                                            \
  inline std::underlying_type_t<Enum> operator&(Enum lhs, Enum rhs)            \
  {                                                                            \
    return static_cast<std::underlying_type_t<Enum>>(lhs) &                    \
           static_cast<std::underlying_type_t<Enum>>(rhs);                     \
  }                                                                            \
  inline std::underlying_type_t<Enum> operator|(Enum lhs, Enum rhs)            \
  {                                                                            \
    return static_cast<std::underlying_type_t<Enum>>(lhs) |                    \
           static_cast<std::underlying_type_t<Enum>>(rhs);                     \
  }                                                                            \
  inline std::underlying_type_t<Enum> operator^(Enum lhs, Enum rhs)            \
  {                                                                            \
    return static_cast<std::underlying_type_t<Enum>>(lhs) ^                    \
           static_cast<std::underlying_type_t<Enum>>(rhs);                     \
  }

namespace glfw
{
namespace detail
{

// Template class representing a smart pointer with unique ownership
template <typename T> class owning_ptr
{
private:
  T *_ptr;

public:
  // Deleted copy constructor to enforce unique ownership
  owning_ptr(const owning_ptr &) = delete;

  // Deleted copy assignment operator to enforce unique ownership
  owning_ptr &operator=(const owning_ptr &) = delete;

  // Default constructor initializing the pointer to nullptr
  constexpr owning_ptr(std::nullptr_t = nullptr) noexcept : _ptr{} {}

  // Constructor taking a raw pointer and transferring ownership
  constexpr owning_ptr(T *ptr_) : _ptr{ptr_} {}

  // Move constructor to transfer ownership from another owning_ptr
  constexpr owning_ptr(owning_ptr &&other) noexcept
      : _ptr{std::exchange(other._ptr, nullptr)}
  {
  }

  // Move assignment operator to transfer ownership from another owning_ptr
  constexpr owning_ptr &operator=(owning_ptr &&other) noexcept
  {
    _ptr = std::exchange(other._ptr, nullptr);
    return *this;
  }

  // Conversion operator to check if the owning_ptr holds a valid object
  [[nodiscard]] constexpr explicit operator bool() const noexcept
  {
    return static_cast<bool>(_ptr);
  }

  // Conversion operator to retrieve the raw pointer value
  [[nodiscard]] constexpr operator T *() const noexcept { return _ptr; }
};

} // namespace detail
} // namespace glfw

#endif // GLFW_HELPER_HPP