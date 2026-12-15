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

#ifndef VKPP_COMMAND_POOL_HPP
#define VKPP_COMMAND_POOL_HPP

#include "device_object_base.hpp"
#include "queue.hpp"
#include "volk.h"
#include <cinttypes>
#include <memory>

namespace vkpp {

// Vulkan Command Pool Wrapper
class command_pool : public device_object_base 
{
private:
  ptr<queue> m_queue_ptr;
  VkCommandPool m_command_pool{VK_NULL_HANDLE};

public:
  // Create a command pool associated with a specific queue
  static ptr<command_pool> create(const ptr<queue> &queue, VkCommandPoolCreateFlags flags = 0);

  // Reset the command pool
  VkResult reset(VkCommandPoolResetFlags flags = 0) const;

  // Get the Vulkan command pool handle
  VkCommandPool get_handle() const { return m_command_pool; }

  // Get the pointer to the associated queue
  const ptr<queue> &get_queue_ptr() const { return m_queue_ptr; }

  // Get the pointer to the associated Vulkan device
  const ptr<device> &get_device_ptr() const override { return m_queue_ptr->get_device_ptr(); };

  // Virtual destructor for proper cleanup
  ~command_pool() override;
};

} // namespace vkpp

#endif // VKPP_COMMAND_POOL_HPP
