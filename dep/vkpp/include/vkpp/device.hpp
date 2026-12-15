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

#ifndef VKPP_DEVICE_HPP
#define VKPP_DEVICE_HPP

#include "physical_device.hpp"
#include "ptr.hpp"
#include "queue_selector.hpp"
#include "surface.hpp"
#include "vk_mem_alloc.h"
#include "volk.h"
#include <memory>
#include <vector>

namespace vkpp 
{

class device : public base 
{
private:
	ptr<physical_device> m_physical_device_ptr;

	physical_device_features_t m_features;
	VkDevice m_device{VK_NULL_HANDLE};
	VkPipelineCache m_pipeline_cache{VK_NULL_HANDLE};
	VmaAllocator m_allocator{VK_NULL_HANDLE}, m_dev_addr_allocator{VK_NULL_HANDLE};

	[[nodiscard]] VkResult create_device(const std::vector<VkDeviceQueueCreateInfo> &queue_create_infos,
	                                     const std::vector<const char *> &extensions, 
                                       const physical_device_features_t &features);

	[[nodiscard]] VkResult create_pipeline_cache();

public:
	static ptr<device> create(const ptr<physical_device> &physical_device,
                            const queue_selector_func &queue_selector_func,
	                          const physical_device_features_t &features, 
                            const std::vector<const char *> &extensions);

	inline VmaAllocator get_allocator_handle() const { 
    return m_allocator; 
  }
	
  inline VmaAllocator get_device_address_allocator_handle() const {
    return m_dev_addr_allocator; 
  }
	
  inline VkPipelineCache get_pipeline_cache_handle() const { 
    return m_pipeline_cache; 
  }
	
  inline const ptr<physical_device> &get_physical_device_ptr() const {
    return m_physical_device_ptr; 
  }
	
  inline VkDevice get_handle() const {
    return m_device; 
  }
	
  inline const physical_device_features_t &get_enabled_features() const {
    return m_features; 
  }

	VkResult wait_idle() const;

	~device() override;
};

} // namespace vkpp

#endif // VKPP_DEVICE_HPP
