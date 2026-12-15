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

#ifndef VKPP_QUEUE_HPP
#define VKPP_QUEUE_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <cinttypes>
#include <memory>
#include <mutex>

namespace vkpp {

class unique_queue : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkQueue m_queue{VK_NULL_HANDLE};
  uint32_t m_family_index;
  mutable std::mutex m_mutex;

public:
  static ptr<unique_queue> create(
    const ptr<device> &device, 
    uint32_t family_index, 
    uint32_t queue_index);
  
  ~unique_queue() override = default;
  
  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  friend class queue;
  friend class present_queue;
};

// only can be created with device creation
class queue : public device_object_base 
{ 
protected:
  ptr<unique_queue> m_unique_queue_ptr;

public:
  static ptr<queue> create(const ptr<unique_queue> &unique_queue);

  ~queue() override = default;

  const ptr<device> &get_device_ptr() const override { return m_unique_queue_ptr->get_device_ptr(); }

  VkQueue get_handle() const { return m_unique_queue_ptr->m_queue; }

  uint32_t get_family_index() const { return m_unique_queue_ptr->m_family_index; }

  std::mutex &get_mutex() const { return m_unique_queue_ptr->m_mutex; }

  VkResult wait_idle() const;
};

class surface;

// only can be created with device creation
class present_queue : public queue 
{ 
private:
  ptr<surface> m_surface_ptr;

public:
  static ptr<present_queue> create(
    const ptr<unique_queue> &unique_queue, 
    const ptr<surface> &surface);

  ~present_queue() override = default;

  const ptr<surface> &get_surface_ptr() const { return m_surface_ptr; }
};

} // namespace vkpp

#endif // VKPP_QUEUE_HPP