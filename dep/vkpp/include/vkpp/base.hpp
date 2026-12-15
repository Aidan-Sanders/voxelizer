/* 
 * Copyright (c) 2023-2024 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef VKPP_BASE_HPP
#define VKPP_BASE_HPP

#include "ptr.hpp"
#include <cassert>

namespace vkpp {

// Base class providing shared pointer functionality
class base : public std::enable_shared_from_this<base> 
{
protected:
  // Get a shared pointer of the derived class as a constant pointer
  template <typename T>
  ptr<const T> get_self_ptr() const 
  {
    assert(!weak_from_this().expired() && "get_self_ptr() called on an object not managed by shared_ptr");
    return std::static_pointer_cast<const T>(shared_from_this());
  }

  // Get a shared pointer of the derived class
  template <typename T>
  ptr<T> get_self_ptr() 
  {
    assert(!weak_from_this().expired() && "get_self_ptr() called on an object not managed by shared_ptr");
    return std::static_pointer_cast<T>(shared_from_this());
  }

public:
  // Default constructor
  base() = default;

  // Virtual destructor for proper polymorphic behavior
  virtual ~base() = default;

  // Delete copy and move semantics to enforce shared ownership
  base(const base &) = delete;
  
  base(base &&) = delete;
  
  base &operator=(const base &) = delete;
  
  base &operator=(base &&) = delete;
};

} // namespace vkpp

#endif // VKPP_BASE_HPP