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

#ifndef VKPP_FENCE_HPP
#define VKPP_FENCE_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace vkpp {

class fence : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkFence m_fence{VK_NULL_HANDLE};

public:
  static ptr<fence> create(const ptr<device> &device, 
                           VkFenceCreateFlags flags = 0);

  bool signaled() const;

  VkFence get_handle() const { return m_fence; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  VkResult wait(uint64_t timeout = UINT64_MAX) const;

  VkResult reset() const;

  ~fence() override;
};

class fence_group 
{
private:
  VkDevice m_device{};
  std::vector<VkFence> m_fences;

public:
  explicit fence_group(const std::vector<ptr<fence>> &fences);

  fence_group(const std::initializer_list<ptr<fence>> &fences);

  void initialize(const std::vector<ptr<fence>> &fences);

  uint32_t get_count() const { return m_fences.size(); }

  const VkFence *get_fences_ptr() const { return m_fences.data(); }

  VkResult wait(VkBool32 wait_all = VK_TRUE, 
                uint64_t timeout = UINT64_MAX) const;

  VkResult reset() const;
};

} // namespace vkpp

#endif // VKPP_FENCE_HPP
