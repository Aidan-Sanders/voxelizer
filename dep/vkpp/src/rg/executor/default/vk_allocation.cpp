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

#include "vk_allocation.hpp"
#include <algorithm>

#include "../vk_helper.hpp"
#include "info.hpp"

namespace vkpp_rg_executor 
{

using meta = metadata;

class rg_memory_allocation final : public vkpp::device_object_base 
{
private:
  vkpp::ptr<vkpp::device> m_device_ptr;
  VmaAllocation m_allocation{VK_NULL_HANDLE};
  VmaAllocationInfo m_info{};

public:
  inline rg_memory_allocation(
    const vkpp::ptr<vkpp::device> &device, 
    const VkMemoryRequirements &memory_requirements,
    const VmaAllocationCreateInfo &create_info)
    : m_device_ptr{device} 
  {
    vmaAllocateMemory(device->get_allocator_handle(), 
                      &memory_requirements, 
                      &create_info, 
                      &m_allocation, &m_info);

    if (create_info.flags & VMA_ALLOCATION_CREATE_MAPPED_BIT) 
    {
      assert(m_info.pMappedData);
    }
  }

  inline ~rg_memory_allocation() final 
  {
    if (m_allocation != VK_NULL_HANDLE)
      vmaFreeMemory(get_device_ptr()->get_allocator_handle(), m_allocation);
  }

  inline const VmaAllocationInfo &get_info() const 
  { 
    return m_info; 
  }

  inline VmaAllocation get_handle() const 
  { 
    return m_allocation; 
  }
  
  const vkpp::ptr<vkpp::device> &get_device_ptr() const final 
  { 
    return m_device_ptr; 
  }
};

class rg_image final : public vkpp::image_base 
{
private:
  vkpp::ptr<vkpp::device> m_device_ptr;
  vkpp::ptr<rg_memory_allocation> m_alloc_ptr;

public:
  inline rg_image(const vkpp::ptr<vkpp::device> &device, 
                  const VkImageCreateInfo &create_info) 
  : m_device_ptr{device} 
  {
    vkCreateImage(get_device_ptr()->get_handle(), 
                  &create_info, nullptr, &m_image);

    m_extent       = create_info.extent;
    m_mip_levels   = create_info.mipLevels;
    m_array_layers = create_info.arrayLayers;
    m_format       = create_info.format;
    m_type         = create_info.imageType;
    m_usage        = create_info.usage;
  }

  inline ~rg_image() final 
  {
    if (m_image != VK_NULL_HANDLE)
      vkDestroyImage(get_device_ptr()->get_handle(), 
                     m_image, nullptr);
  };

  const vkpp::ptr<vkpp::device> &get_device_ptr() const final 
  { 
    return m_device_ptr; 
  }
  
  inline void set_alloc_ptr(
    const vkpp::ptr<rg_memory_allocation> &alloc_ptr) 
  { 
    m_alloc_ptr = alloc_ptr; 
  }
};

class rg_buffer final : public vkpp::buffer_base 
{
private:
  vkpp::ptr<vkpp::device> m_device_ptr;
  vkpp::ptr<rg_memory_allocation> m_alloc_ptr;

public:
  inline rg_buffer(const vkpp::ptr<vkpp::device> &device, 
                   const VkBufferCreateInfo &create_info)
  : m_device_ptr{device} 
  {
    vkCreateBuffer(get_device_ptr()->get_handle(), 
                   &create_info, nullptr, &m_buffer);

    m_size = create_info.size;
  }

  inline ~rg_buffer() final 
  {
    if (m_buffer != VK_NULL_HANDLE)
      vkDestroyBuffer(get_device_ptr()->get_handle(), 
                      m_buffer, nullptr);
  }

  const vkpp::ptr<vkpp::device> &get_device_ptr() const final 
  { 
    return m_device_ptr; 
  }
  
  inline void set_alloc_ptr(
    const vkpp::ptr<rg_memory_allocation> &alloc_ptr) 
  { 
    m_alloc_ptr = alloc_ptr; 
  }
};

vk_allocation vk_allocation::create(
  const vkpp::ptr<vkpp::device> &device_ptr, 
  const args_t &args) 
{
  args.col.clear_info(&resource_info_t::vk_allocation);

  vk_allocation alloc = {};
  alloc.m_device_ptr = device_ptr;

  alloc.init_alias_relation(args);
  alloc.create_vk_resources(args);
  alloc.create_vk_allocations(args);
  alloc.bind_vk_resources(args);
  alloc.create_resource_views(args);

  return alloc;
}

void vk_allocation::init_alias_relation(const args_t &args) 
{
  m_resource_alias_relation.reset(
    args.dep.get_root_resource_count(), 
    args.dep.get_root_resource_count()
  );
}

void vk_allocation::create_vk_resources(const args_t &args) 
{
  const auto create_image = [&](const internal_image auto *p_image) 
  {
    auto &vk_alloc = get_vk_alloc(p_image);

    auto &alloc_info = meta::get_alloc_info(p_image);
    auto &view_info = meta::get_view_info(p_image);

    VkImageCreateInfo create_info = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    create_info.usage = alloc_info.vk_usages;
    // if (image_info.is_transient)
    //     create_info.usage |= VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    create_info.format = alloc_info.vk_format;
    create_info.samples = VK_SAMPLE_COUNT_1_BIT;
    create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    create_info.imageType = alloc_info.vk_type;
    
    { // Set Size Info
      VkExtent3D &extent = create_info.extent;
      extent = {1, 1, 1};

      const sub_image_size &size = view_info.size;
      switch (create_info.imageType) 
      {
      case VK_IMAGE_TYPE_1D: 
      {
        extent.width = size.get_extent().width;
        create_info.mipLevels = size.get_mip_levels();
        create_info.arrayLayers = size.get_array_layers();
      } break;
      case VK_IMAGE_TYPE_2D: 
      {
        extent.width = size.get_extent().width;
        extent.height = size.get_extent().height;
        create_info.mipLevels = size.get_mip_levels();
        create_info.arrayLayers = size.get_array_layers();
      } break;
      case VK_IMAGE_TYPE_3D: 
      {
        extent.width = size.get_extent().width;
        extent.height = size.get_extent().height;
        extent.depth = std::max(size.get_extent().depth, 
                                size.get_array_layers());
        create_info.mipLevels = size.get_mip_levels();
        create_info.arrayLayers = 1;
      } break;
      default:;
      }
    }

    vk_alloc.image.vk_image = std::make_shared<rg_image>(m_device_ptr, create_info);
    vkGetImageMemoryRequirements(
      m_device_ptr->get_handle(), 
      vk_alloc.image.vk_image->get_handle(),
      &vk_alloc.vk_mem_reqs);
  };

  const auto create_buffer = [&](const internal_buffer auto *p_buffer) 
  {
    auto &vk_alloc = get_vk_alloc(p_buffer);

    auto &alloc_info = meta::get_alloc_info(p_buffer);
    auto &view_info = meta::get_view_info(p_buffer);

    VkBufferCreateInfo create_info = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    create_info.usage              = alloc_info.vk_usages;
    create_info.sharingMode        = VK_SHARING_MODE_EXCLUSIVE;
    create_info.size               = view_info.size;

    vk_alloc.buffer.vk_buffer = std::make_shared<rg_buffer>(
      m_device_ptr, create_info
    );

    vkGetBufferMemoryRequirements(
      m_device_ptr->get_handle(), 
      vk_alloc.buffer.vk_buffer->get_handle(),
      &vk_alloc.vk_mem_reqs
    );
  };

  for (const resource_base *p_resource : args.meta.get_int_root_resources())
    p_resource->visit(overloaded_t(
      create_image, create_buffer, [](auto &&) {})
    );
}

inline static constexpr VkDeviceSize div_ceil(VkDeviceSize l, VkDeviceSize r) 
{ 
  return (l / r) + (l % r ? 1 : 0); 
}

std::tuple<VkDeviceSize, uint32_t> vk_allocation::fetch_memory_requirements(
  std::ranges::input_range auto &&resources) 
{
  VkDeviceSize alignment = 1;
  uint32_t memory_type_bits = -1;
  
  for (const resource_base *p_resource : resources) 
  {
    const auto &mem_reqs = get_vk_alloc(p_resource).vk_mem_reqs;
    alignment = std::max(alignment, mem_reqs.alignment);
    memory_type_bits &= mem_reqs.memoryTypeBits;
  }
  return {alignment, memory_type_bits};
}

void vk_allocation::alloc_naive(
  std::ranges::input_range auto &&resources, 
  const VmaAllocationCreateInfo &create_info) 
{
  auto [alignment, memory_type_bits] = fetch_memory_requirements(resources);
  VkDeviceSize mem_total = 0;
  
  for (const resource_base *p_resource : resources) 
  {
    auto &vk_alloc = get_vk_alloc(p_resource);
    vk_alloc.mem_offset = mem_total * alignment;
    mem_total += div_ceil(vk_alloc.vk_mem_reqs.size, alignment);
  }

  if (mem_total == 0)
    return;

  VkMemoryRequirements mem_reqs = {
    .size = mem_total * alignment,
    .alignment = alignment,
    .memoryTypeBits = memory_type_bits,
  };
  
  auto mem_alloc = vkpp::make_ptr<rg_memory_allocation>(
    m_device_ptr, mem_reqs, create_info
  );

  for (const resource_base *p_resource : resources)
    get_vk_alloc(p_resource).vk_mem_alloc = mem_alloc;
}

namespace alloc_optimal 
{

// An AABB indicates a placed resource
struct mem_block_t 
{
  VkDeviceSize mem_begin, mem_end;
  const resource_base *p_resource;
};

struct mem_event_t 
{
  VkDeviceSize mem_pos;
  uint32_t cnt;
  inline bool operator<(const mem_event_t &r) const 
  { 
    return mem_pos < r.mem_pos; 
  }
};

} // namespace alloc_optimal

void vk_allocation::alloc_optimal(
  const args_t &args, 
  std::ranges::input_range auto &&resources,
  const VmaAllocationCreateInfo &create_info) 
{
  auto [alignment, memory_type_bits] = fetch_memory_requirements(resources);

  std::ranges::sort(resources, [&](const resource_base *p_l, const resource_base *p_r) -> bool 
  {
    const auto &reqs_l = get_vk_alloc(p_l).vk_mem_reqs, reqs_r = get_vk_alloc(p_r).vk_mem_reqs;
    return reqs_l.size > reqs_r.size || (reqs_l.size == reqs_r.size 
                                      && args.dep.is_resource_less(p_l, p_r));
  });

  using alloc_optimal::mem_block_t;
  using alloc_optimal::mem_event_t;

  std::vector<mem_block_t> blocks;
  std::vector<mem_event_t> events;
  blocks.reserve(resources.size());
  events.reserve(resources.size() << 1u);

  VkDeviceSize mem_total = 0;

  for (const resource_base *p_resource : resources) 
  {
    // Find an empty position to place
    events.clear();
    for (const auto &block : blocks)
      if (args.dep.is_resource_conflicted(p_resource, block.p_resource)) 
      {
        events.push_back({block.mem_begin, 1});
        events.push_back({block.mem_end, (uint32_t)-1});
      }

    std::sort(events.begin(), events.end());

    VkDeviceSize required_mem_size = div_ceil(
      get_vk_alloc(p_resource).vk_mem_reqs.size, 
      alignment);

    VkDeviceSize optimal_mem_pos = 0, optimal_mem_size = std::numeric_limits<VkDeviceSize>::max();
    if (!events.empty()) 
    {
      if (events.front().mem_pos >= required_mem_size)
        optimal_mem_size = events.front().mem_pos;
      else
        optimal_mem_pos = events.back().mem_pos;

      for (std::size_t i = 1; i < events.size(); ++i) 
      {
        events[i].cnt += events[i - 1].cnt;
        if (events[i - 1].cnt == 0 && events[i].cnt == 1) 
        {
          VkDeviceSize cur_mem_pos = events[i - 1].mem_pos,
                       cur_mem_size = events[i].mem_pos - events[i - 1].mem_pos;
          
          if (required_mem_size <= cur_mem_size && cur_mem_size < optimal_mem_size) 
          {
            optimal_mem_size = cur_mem_size;
            optimal_mem_pos = cur_mem_pos;
          }
        }
      }
    }

    get_vk_alloc(p_resource).mem_offset = optimal_mem_pos * alignment;
    mem_total = std::max(mem_total, optimal_mem_pos + required_mem_size);

    blocks.push_back({
      optimal_mem_pos, 
      optimal_mem_pos + required_mem_size, 
      p_resource
    });
  }

  // Append alias relationships
  for (const resource_base *p_l : resources) 
  {
    const auto &alloc_l = get_vk_alloc(p_l);
    for (const resource_base *p_r : resources) 
    {
      const auto &alloc_r = get_vk_alloc(p_r);
      // Check Overlapping
      if (alloc_l.mem_offset + alloc_l.vk_mem_reqs.size > alloc_r.mem_offset &&
          alloc_r.mem_offset + alloc_r.vk_mem_reqs.size > alloc_l.mem_offset)
        m_resource_alias_relation.add(dependency::get_resource_root_id(p_l), 
          dependency::get_resource_root_id(p_r));
    }
  }

  if (mem_total == 0)
    return;

  VkMemoryRequirements mem_reqs = {
    .size = mem_total * alignment,
    .alignment = alignment,
    .memoryTypeBits = memory_type_bits,
  };

  auto mem_alloc = vkpp::make_ptr<rg_memory_allocation>(
    m_device_ptr, mem_reqs, create_info
  );

  for (const resource_base *p_resource : resources)
    get_vk_alloc(p_resource).vk_mem_alloc = mem_alloc;
}

void vk_allocation::create_vk_allocations(const args_t &args) 
{
  std::vector<const resource_base *> optimal_resources, 
                                     mapped_resources;

  for (const resource_base *p_resource : args.meta.get_int_root_resources())
    p_resource->visit(overloaded_t(
      [&](const internal_image auto *p_image) 
      { 
        optimal_resources.push_back(p_image); 
      },
      [&](const internal_buffer auto *p_buffer) 
      {
        (meta::get_alloc_info(p_buffer).mapped ? mapped_resources : optimal_resources).push_back(p_buffer);
      },
      [](auto &&) {}));
  
  alloc_optimal(
    args, optimal_resources,
    VmaAllocationCreateInfo{
      .flags = /* VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT | */ VMA_ALLOCATION_CREATE_CAN_ALIAS_BIT,
      .requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
    });

  alloc_naive(
    mapped_resources,
    VmaAllocationCreateInfo{
      .flags = /* VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT | */ VMA_ALLOCATION_CREATE_MAPPED_BIT |
      VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
      .requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
    });
}

void vk_allocation::bind_vk_resources(const args_t &args) 
{
  for (const resource_base *p_resource : args.meta.get_int_root_resources()) 
  {
    auto &vk_alloc = get_vk_alloc(p_resource);

    p_resource->visit(overloaded_t(
      [&](const internal_image auto *p_image) 
      {
        auto &vk_image = vk_alloc.image.vk_image;

        auto vma_allocation = vk_alloc.vk_mem_alloc->get_handle();
        vmaBindImageMemory2(m_device_ptr->get_allocator_handle(), 
                            vma_allocation, vk_alloc.mem_offset,
                            vk_image->get_handle(), nullptr);
        
        static_cast<rg_image *>(vk_image.get())->set_alloc_ptr(vk_alloc.vk_mem_alloc);
      },
      [&](const internal_buffer auto *p_buffer) 
      {
        auto &vk_buffer = vk_alloc.buffer.vk_buffer;
        auto *mapped_data = (uint8_t *)vk_alloc.vk_mem_alloc->get_info().pMappedData;

        auto vma_allocation = vk_alloc.vk_mem_alloc->get_handle();
        vmaBindBufferMemory2(m_device_ptr->get_allocator_handle(), 
                             vma_allocation, vk_alloc.mem_offset,
                             vk_buffer->get_handle(), nullptr);

        static_cast<rg_buffer *>(vk_buffer.get())->set_alloc_ptr(vk_alloc.vk_mem_alloc);
        vk_alloc.buffer.p_mapped = mapped_data ? mapped_data + vk_alloc.mem_offset : nullptr;
      },
      [](auto &&) {}));
  }
}

void vk_allocation::create_resource_views(const args_t &args) 
{
  const auto create_image_view = [&](const internal_image auto *p_image) 
  {
    const auto &root_vk_alloc = get_vk_alloc(dependency::get_root_resource(p_image)).image;

    const auto &view = meta::get_view_info(p_image);

    VkImageViewCreateInfo create_info = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    create_info.format = root_vk_alloc.vk_image->get_format();
    create_info.viewType = p_image->get_view_type();
    create_info.subresourceRange.baseArrayLayer = view.base_layer;
    create_info.subresourceRange.layerCount = view.size.get_array_layers();
    create_info.subresourceRange.baseMipLevel = view.size.get_base_mip_level();
    create_info.subresourceRange.levelCount = view.size.get_mip_levels();
    create_info.subresourceRange.aspectMask = vk_image_aspect_flags_from_vk_format(create_info.format);

    auto &vk_image_alloc = get_vk_alloc(p_image).image;
    vk_image_alloc.vk_image_view = vkpp::image_view::create(root_vk_alloc.vk_image, create_info);
  };

  const auto create_buffer_view = [&](const internal_buffer auto *p_buffer) 
  {
    const auto &root_vk_alloc = get_vk_alloc(dependency::get_root_resource(p_buffer)).buffer;
    const auto &view = meta::get_view_info(p_buffer);

    auto &vk_buffer_alloc = get_vk_alloc(p_buffer).buffer;
    vk_buffer_alloc.buffer_view = {
      .buffer = root_vk_alloc.vk_buffer,
      .offset = view.offset,
      .size = view.size,
    };

    vk_buffer_alloc.p_mapped = root_vk_alloc.p_mapped 
                             ? static_cast<char *>(root_vk_alloc.p_mapped) + view.offset 
                             : nullptr;
  };

  for (const resource_base *p_resource : args.meta.get_int_resources())
    p_resource->visit(overloaded_t(
      create_image_view, 
      create_buffer_view, 
      [](auto &&) {}));
}

} // namespace vkpp_rg_executor