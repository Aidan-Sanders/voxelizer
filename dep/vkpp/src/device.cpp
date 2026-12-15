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

#include "vkpp/device.hpp"
#include "vkpp/queue.hpp"
#include <algorithm>
#include <vkpp/allocator.hpp>
#include <ranges>
#include <set>

namespace vkpp 
{

class queue_selection_resolver 
{
private:
	std::vector<queue_selection> m_queue_selections;
	std::map<uint32_t, std::vector<std::vector<queue_selection *>>> m_queue_creations;

public:
	queue_selection_resolver(
    const ptr<physical_device> &physical_device, 
    std::vector<queue_selection> &&queue_selections);

	void enumerate_device_queue_create_infos(
    std::vector<VkDeviceQueueCreateInfo> *out_create_infos,
	  std::vector<float> *out_priorities) const;

	void fetch_device_queues(const ptr<device> &device) const;
};

device::~device() 
{
	if (m_pipeline_cache)
		vkDestroyPipelineCache(m_device, m_pipeline_cache, nullptr);
	
  if (m_allocator)
		vmaDestroyAllocator(m_allocator);
	
  if (m_dev_addr_allocator)
		vmaDestroyAllocator(m_dev_addr_allocator);
	
  if (m_device)
		vkDestroyDevice(m_device, nullptr);
}

ptr<device> device::create(
  const ptr<physical_device> &physical_device, 
  const queue_selector_func &queue_selector_func,
  const physical_device_features_t &features, 
  const std::vector<const char *> &extensions) 
{
	auto ret = std::make_shared<device>();
	ret->m_physical_device_ptr = physical_device;

	std::vector<queue_selection> queue_selections = queue_selector_func(physical_device);
	if (queue_selections.empty())
		return nullptr;
	
  queue_selection_resolver queue_resolver{
    physical_device, 
    std::move(queue_selections)
  };
	
  std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
	std::vector<float> queue_priorities;
	queue_resolver.enumerate_device_queue_create_infos(
    &queue_create_infos, &queue_priorities
  );

	if (ret->create_device(
    queue_create_infos, extensions, features
  ) != VK_SUCCESS)
		return nullptr;
	
  volkLoadDevice(ret->m_device);

	ret->m_allocator = allocator::create_handle(ret, {});
	if (ret->m_allocator == VK_NULL_HANDLE)
		return nullptr;

	ret->m_dev_addr_allocator = allocator::create_handle(ret, {
    .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT
  });

	if (ret->m_dev_addr_allocator == VK_NULL_HANDLE)
		return nullptr;
	
  if (ret->create_pipeline_cache() != VK_SUCCESS)
		return nullptr;
	
  ret->m_features = features;
	queue_resolver.fetch_device_queues(ret);
	return ret;
}

VkResult device::create_device(
  const std::vector<VkDeviceQueueCreateInfo> &queue_create_infos,
  const std::vector<const char *> &extensions, 
  const physical_device_features_t &features) 
{
	VkDeviceCreateInfo create_info = {};
	create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	create_info.pQueueCreateInfos = queue_create_infos.data();
	create_info.queueCreateInfoCount = queue_create_infos.size();
	// features.robustBufferAccess = VK_FALSE; // from ARM/AMD best practice
	create_info.pEnabledFeatures = &features.vk10;
	create_info.enabledExtensionCount = extensions.size();
	create_info.ppEnabledExtensionNames = extensions.data();
	create_info.enabledLayerCount = 0;
	create_info.pNext = &features.vk11;

	return vkCreateDevice(
    m_physical_device_ptr->get_handle(), 
    &create_info, nullptr, &m_device);
}

VkResult device::create_pipeline_cache() 
{
	VkPipelineCacheCreateInfo create_info = {};
	create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
	return vkCreatePipelineCache(m_device, &create_info, nullptr, &m_pipeline_cache);
}

VkResult device::wait_idle() const 
{ 
  return vkDeviceWaitIdle(m_device); 
}

queue_selection_resolver::queue_selection_resolver(
  const ptr<physical_device> &physical_device,
  std::vector<queue_selection> &&queue_selections)
: m_queue_selections{std::move(queue_selections)} 
{
	// transform index_specifiers to queue_indices
	std::map<uint32_t, std::set<uint32_t>> queue_sets;
	std::map<uint32_t, std::map<uint32_t, uint32_t>> queue_tables;

	for (const auto &i : m_queue_selections)
		queue_sets[i.get_family()].insert(i.get_index_specifier());

	for (const auto &i : queue_sets) 
  {
		uint32_t queue_count = physical_device->get_queue_family_properties()[i.first].queueCount;
		m_queue_creations[i.first].resize(std::min((uint32_t)i.second.size(), queue_count));

		std::map<uint32_t, uint32_t> table;
		uint32_t cnt = 0;
		for (uint32_t x : i.second)
			table[x] = (cnt++) % queue_count;

		queue_tables[i.first] = std::move(table);
	}

	for (auto &i : m_queue_selections) 
  {
		uint32_t queue_index = queue_tables[i.get_family()][i.get_index_specifier()];
		m_queue_creations[i.get_family()][queue_index].push_back(&i);
	}
}

void queue_selection_resolver::enumerate_device_queue_create_infos(
  std::vector<VkDeviceQueueCreateInfo> *out_create_infos,
  std::vector<float> *out_priorities) const 
{
	out_create_infos->clear();
	out_priorities->clear();

	if (m_queue_creations.empty())
		return;

	uint32_t max_queue_count = 0;
	for (const auto &i : m_queue_creations) 
  {
		if (i.second.size() > max_queue_count)
			max_queue_count = i.second.size();
	}
	out_priorities->resize(max_queue_count, 1.0f);

	for (const auto &i : m_queue_creations) 
  {
		VkDeviceQueueCreateInfo info = {};
		info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		info.queueFamilyIndex = i.first;
		info.queueCount = i.second.size();
		info.pQueuePriorities = out_priorities->data();
		out_create_infos->push_back(info);
	}
}

void queue_selection_resolver::fetch_device_queues(const ptr<device> &device) const 
{
	for (const auto &creation : m_queue_creations) 
  {
		uint32_t family = creation.first;
		for (uint32_t index = 0; index < creation.second.size(); ++index) 
    {
			ptr<unique_queue> unique_queue = unique_queue::create(device, family, index);
			for (queue_selection *selection : creation.second[index]) 
      {
				if (selection->is_present_queue())
					selection->get_present_queue_target_ref() = present_queue::create(
            unique_queue, selection->get_surface_ptr()
          );
				else 
        {
					selection->get_queue_target_ref() = queue::create(unique_queue);
				}
			}
		}
	}
}

} // namespace vkpp