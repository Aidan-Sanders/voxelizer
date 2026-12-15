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

#include "vkpp/queue.hpp"
#include <memory>

namespace vkpp {

ptr<unique_queue> unique_queue::create(
  const ptr<device> &device, uint32_t family_index, uint32_t queue_index) 
{
  auto ret            = std::make_shared<unique_queue>();
  ret->m_device_ptr   = device;
  ret->m_family_index = family_index;
  vkGetDeviceQueue(device->get_handle(), family_index, queue_index, &ret->m_queue);
  return ret;
}

ptr<queue> queue::create(const ptr<unique_queue> &unique_queue) 
{
  auto ret                = std::make_shared<queue>();
  ret->m_unique_queue_ptr = unique_queue;
  return ret;
}

VkResult queue::wait_idle() const 
{
  std::lock_guard<std::mutex> lock_guard{get_mutex()};
  return vkQueueWaitIdle(m_unique_queue_ptr->m_queue);
}

ptr<present_queue> present_queue::create(
  const ptr<unique_queue> &unique_queue, const ptr<surface> &surface) 
{
  auto ret                = std::make_shared<present_queue>();
  ret->m_unique_queue_ptr = unique_queue;
  ret->m_surface_ptr      = surface;
  return ret;
}

} // namespace vkpp