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
#ifndef GLFWPP_VERSION_HPP
#define GLFWPP_VERSION_HPP

#include <GLFW/glfw3.h>

namespace glfw
{

// Represents a version with major, minor, and revision components.
struct version
{
  int major;    // Major version number.
  int minor;    // Minor version number.
  int revision; // Revision version number.
};

// Returns the compile-time version of GLFW.
[[nodiscard]] constexpr inline version get_compile_time_version()
{
  return version{GLFW_VERSION_MAJOR, GLFW_VERSION_MINOR, GLFW_VERSION_REVISION};
}

// Returns the runtime version of GLFW obtained using glfwGetVersion function.
[[nodiscard]] inline version get_runtime_version()
{
  version version{};
  glfwGetVersion(&version.major, &version.minor, &version.revision);
  return version;
}

// Returns a string describing the compile-time and runtime versions of GLFW.
[[nodiscard]] inline const char *get_version_string()
{
  return glfwGetVersionString();
}

} // namespace glfw

#endif // GLFWPP_VERSION_HPP