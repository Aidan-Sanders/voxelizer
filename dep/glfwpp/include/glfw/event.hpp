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
#ifndef GLFWPP_EVENT_HPP
#define GLFWPP_EVENT_HPP

#include <GLFW/glfw3.h>
#include <functional>
#include <list>

namespace glfw
{

// Template class representing a generic event with a variable number of
// arguments
template <typename... Args> class event
{
private:
  std::function<void(Args...)> handler;

public:
  // Set the callback function for the event
  template <typename CallbackT> void set_callback(CallbackT &&callback)
  {
    handler = std::forward<CallbackT>(callback);
  }

  // Call the event with the specified arguments
  void operator()(Args... args)
  {
    if (handler)
      handler(args...);
  }
};

// Function to poll GLFW events
inline void poll_events() { glfwPollEvents(); }

// Function to wait for GLFW events
inline void wait_events() { glfwWaitEvents(); }

// Function to wait for GLFW events with a specified timeout
inline void wait_events(double timeout) { glfwWaitEventsTimeout(timeout); }

// Function to post an empty event to the GLFW event queue
inline void post_empty_event() { glfwPostEmptyEvent(); }

} // namespace glfw

#endif // GLFWPP_EVENT_HPP