//
// Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification,
// are not permitted without the express permission of Refuge Studios Pty Ltd.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by Refuge Studios Pty Ltd.
// Unauthorized use, reproduction, or distribution of this Software, or any portion
// of it, may result in severe civil and criminal penalties and will be prosecuted
// to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
// PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
// OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
// OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
#include <glfw/glfw.hpp>
#include <string>
#include <vector>
#include <algorithm>

static void keyboard_callback(glfw::window& wnd, glfw::key_code key_code, int, glfw::key_state state, glfw::modifier_key_bit)
{
  if (key_code == glfw::key_code::escape && state == glfw::key_state::release)
    wnd.set_should_close(true);
}

int main()
{
  std::vector<glfw::window> v{};

  [[maybe_unused]] auto library = glfw::init();

  for (int windows = 0; windows < 11; ++windows)
  {
    v.emplace_back(640, 480, ("Window " + std::to_string(windows)).c_str());
    v.back().key_event.set_callback(keyboard_callback);
  }

  while (!v.empty())
  {
    glfw::poll_events();

    v.erase(
      std::remove_if(v.begin(), v.end(), [](const glfw::window& wnd) {
        return wnd.should_close();
      }),
      v.end());
  }
}
