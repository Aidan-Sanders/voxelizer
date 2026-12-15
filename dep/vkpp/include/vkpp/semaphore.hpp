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

#ifndef VKPP_SEMAPHORE_HPP
#define VKPP_SEMAPHORE_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <memory>
#include <vector>

namespace vkpp {
  
class semaphore : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkSemaphore m_semaphore{VK_NULL_HANDLE};

public:
  static ptr<semaphore> create(const ptr<device> &device);

  VkSemaphore get_handle() const { return m_semaphore; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  ~semaphore() override;
};

class semaphore_group 
{
private:
  std::vector<VkSemaphore> m_semaphores;

public:
  semaphore_group() = default;

  semaphore_group(const std::initializer_list<ptr<semaphore>> &semaphores);

  explicit semaphore_group(const std::vector<ptr<semaphore>> &semaphores);

  void initialize(const std::vector<ptr<semaphore>> &semaphores);

  uint32_t get_count() const { return m_semaphores.size(); }

  const VkSemaphore *get_semaphores_ptr() const { return m_semaphores.data(); }
};

class semaphore_stage_group 
{
private:
  std::vector<VkSemaphore> m_semaphores;
  std::vector<VkPipelineStageFlags> m_stages;

public:
  semaphore_stage_group() = default;

  semaphore_stage_group(const std::initializer_list<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores);

  explicit semaphore_stage_group(const std::vector<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores);

  void initialize(const std::vector<std::pair<ptr<semaphore>, VkPipelineStageFlags>> &stage_semaphores);

  uint32_t get_count() const { return m_semaphores.size(); }

  const VkSemaphore *get_semaphores_ptr() const { return m_semaphores.data(); }

  const VkPipelineStageFlags *get_wait_stages_ptr() const { return m_stages.data(); }
};

} // namespace vkpp

#endif // VKPP_SEMAPHORE_HPP