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

#include "metadata.hpp"

#include "../vk_helper.hpp"

namespace vkpp_rg_executor 
{

metadata metadata::create(const args_t &args) 
{
  args.col.clear_info(
    &resource_info_t::metadata, 
    &pass_info_t::metadata);

  metadata r = {};
  r.classify_resources(args);
  r.fetch_external_infos(args);
  r.fetch_alloc_sizes(args);
  fetch_alloc_usages(args);
  r.propagate_alloc_info(args);
  fetch_render_areas(args);
  return r;
}

void metadata::classify_resources(const metadata::args_t &args) 
{
  for (const resource_base *p_resource : args.dep.get_resources()) 
  {
    if (p_resource->get_state() == vkpp_rg::interface::resource_state::k_external) 
    {
      assert(dependency::is_root_resource(p_resource));
      m_external_resources.push_back(p_resource);
    } 
    else 
    {
      m_internal_resources.push_back(p_resource);
      if (dependency::is_root_resource(p_resource))
        m_internal_root_resources.push_back(p_resource);
    }
  }
}

void metadata::fetch_external_infos(const args_t &args) 
{
  for (const resource_base *p_resource : m_external_resources)
    p_resource->visit(overloaded_t(
        [](const external_image_base *p_ext_image) 
        {
          const auto &vk_view = p_ext_image->get_vk_image_view();
          const auto &vk_image = vk_view->get_image_ptr();
          const auto &vk_sub_range = vk_view->get_subresource_range();
          get_view(p_ext_image) = {
            .size = sub_image_size(
              vk_image->get_extent(), 
              vk_sub_range.layerCount,
              vk_sub_range.baseMipLevel, vk_sub_range.levelCount),
              .base_layer = vk_view->get_subresource_range().baseArrayLayer
          };

          get_alloc(p_ext_image) = {
            .vk_type = vk_image->get_type(),
            .vk_format = vk_image->get_format(),
            .vk_usages = vk_image->get_usage()
          };
        },

        [](const external_buffer_base *p_ext_buffer) 
        {
          const auto &view = p_ext_buffer->get_buffer_view();
          get_view(p_ext_buffer) = {.offset = view.offset, .size = view.size};
          get_alloc(p_ext_buffer) = {.vk_usages = view.buffer->get_usage()};
        },
        [](auto &&) {}));
}

void metadata::propagate_alloc_info(const args_t &args) 
{
  for (const resource_base *p_resource : m_internal_resources)
    if (!dependency::is_root_resource(p_resource))
      p_resource->visit([](const auto *p_resource) 
      {
        get_alloc(p_resource) = get_alloc(dependency::get_root_resource(p_resource));
      });
}

auto metadata::get_size(const args_t &args, const auto &size_variant) 
{
  const auto get_size_visitor = overloaded_t(
    [&](const std::invocable<VkExtent2D> auto &size_func) 
    { 
      return size_func(args.render_graph.get_canvas_size());
    },
    [](const auto &size) { return size; });

  return std::visit(get_size_visitor, size_variant);
}

void metadata::combine_image(const metadata::args_t &args, 
                             const internal_image auto *p_alloc_image) 
{
  auto &alloc = get_alloc(p_alloc_image);

  const auto combine_impl = [&](const internal_image auto *p_view_image, auto &&combine) 
  {
    auto &view = get_view(p_view_image);
    update_vk_image_type_from_vk_image_view_type(&alloc.vk_type, 
                                                  p_view_image->get_view_type());
    view.size = overloaded_t(
      // Combined Image
      [&](const combined_image *p_combined_image) -> sub_image_size 
      {
        sub_image_size size = {};
        VkFormat format = VK_FORMAT_UNDEFINED;

        for (auto [p_sub, _, _1] : args.dep.get_resource_graph().get_out_edges(p_combined_image))
          // Foreach Sub-Image
          p_sub->visit(overloaded_t(
            [&](const internal_image auto *p_sub) 
            {
              combine(p_sub, combine);

              const auto &sub_size = get_view(p_sub).size;
              if (!size.merge(sub_size))
                throw_error(error::image_not_merge_t{
                  .key = p_combined_image->get_global_key()
                });

              // Base Layer (Offset)
              get_view(p_sub).base_layer = size.get_array_layers() - sub_size.get_array_layers();
            },
            [](auto &&) {}));

          return size;
        },
        // Managed Image
        [&](const managed_image *p_managed_image) -> sub_image_size 
        {
          // Maintain VkFormat
          VkFormat &alloc_format = alloc.vk_format;
          if (alloc_format != VK_FORMAT_UNDEFINED 
           && alloc_format != p_managed_image->get_format())
            throw_error(error::image_not_merge_t{
              .key = p_managed_image->get_global_key()
            });

          alloc_format = p_managed_image->get_format();

          return get_size(args, p_managed_image->get_size());
        })(p_view_image);
  };
  
  combine_impl(p_alloc_image, combine_impl);

  // Base Mip Level should be 0
  if (get_view(p_alloc_image).size.get_base_mip_level() != 0)
    throw_error(error::image_not_merge_t{
      .key = p_alloc_image->get_global_key()
    });

  // Accumulate Base Layer Offsets
  const auto accumulate_base_impl = overloaded_t(
    [&](const combined_image *p_combined_image, 
        auto &&accumulate_base) -> void 
    {
      for (auto [p_sub, _, _1] : args.dep.get_resource_graph().get_out_edges(p_combined_image)) 
      {
        p_sub->visit(overloaded_t(
          [&](const internal_image auto *p_sub) 
          {
            get_view(p_sub).base_layer += get_view(p_combined_image).base_layer;
          },
          [](auto &&) {}));

        p_sub->visit(overloaded_t([&](
          const combined_image *p_sub) 
          { 
            accumulate_base(p_sub, accumulate_base); 
          },
          [](auto &&) {}));
        }
      },
      [](auto &&, auto &&) {});
  
  accumulate_base_impl(p_alloc_image, accumulate_base_impl);
}

void metadata::combine_buffer(const metadata::args_t &args, 
                              const internal_buffer auto *p_alloc_buffer) 
{
  auto &alloc = get_alloc(p_alloc_buffer);

  const auto combine_impl = [&](const internal_buffer auto *p_view_buffer, 
                                VkDeviceSize offset, auto &&combine) 
  {
    auto &view = get_view(p_view_buffer);
    view.offset = offset;
    view.size = overloaded_t(
      // Combined Image
      [&](const combined_buffer *p_combined_buffer) -> VkDeviceSize 
      {
        VkDeviceSize size = 0;
        for (auto [p_sub, _, _1] : args.dep.get_resource_graph().get_out_edges(p_combined_buffer))
          // Foreach Sub-Image
          p_sub->visit(overloaded_t(
            [&](const internal_buffer auto *p_sub) 
            {
              combine(p_sub, offset + size, combine);
              size += get_view(p_sub).size;
            },
            [](auto &&) {}));
        
        return size;
      },
      // Managed Buffer
      [&](const managed_buffer *p_managed_buffer) -> VkDeviceSize 
      {
        alloc.mapped |= p_managed_buffer->is_mapped();
        return get_size(args, p_managed_buffer->get_size());
      })(p_view_buffer);
  };

  combine_impl(p_alloc_buffer, 0, combine_impl);
}

void metadata::fetch_alloc_sizes(const args_t &args) 
{
  for (const resource_base *p_resource : m_internal_root_resources)
    // Collect Size
    p_resource->visit(overloaded_t([&](
      const internal_image auto *p_image) 
    {
      combine_image(args, p_image); 
    },
    [&](const internal_buffer auto *p_buffer)
    { 
      combine_buffer(args, p_buffer); 
    },
    [](auto &&) {}));
}

void metadata::fetch_alloc_usages(const args_t &args) 
{
  for (const auto *p_pass : args.dep.get_passes()) 
  {
    for (const input_base *p_input : dependency::get_pass_inputs(p_pass))
      dependency::get_input_resource(p_input)->visit(overloaded_t(
        [&](const internal_resource auto *p_resource) 
        {
          get_alloc(dependency::get_root_resource(p_resource)).vk_usages |=
            usage_get_creation_usages(p_input->get_usage());
        },
        [](auto &&) {}));
  }
}

void metadata::fetch_render_areas(const metadata::args_t &args) 
{
  auto graphics_pass_visitor = [&](const graphics_pass_base *p_graphics_pass) 
  {
    const auto &opt_area = p_graphics_pass->get_opt_render_area();
    if (opt_area) 
    {
      get_meta(p_graphics_pass).render_area = std::visit(
        overloaded_t([&](const std::invocable<VkExtent2D> auto &area_func) 
        {
          return area_func(args.render_graph.get_canvas_size());
        },
        [](const render_pass_area_t &area) { return area; }),
        *opt_area);
    } 
    else 
    {
      // Loop through Pass Inputs and find the largest attachment
      render_pass_area_t area = {};
      for (const input_base *p_input : dependency::get_pass_inputs(p_graphics_pass)) 
      {
        if (!usage_is_attachment(p_input->get_usage()))
          continue;
        
        dependency::get_input_resource(p_input)->visit(overloaded_t(
          [&](const image_resource auto *p_image) 
          {
            const auto &size = metadata::get_view_info(p_image).size;
            area.layers = std::max(area.layers, size. get_array_layers());
            auto [width, height, _] = size.get_base_mip_extent();
            area.extent.width = std::max(area.extent.width, width);
            area.extent.height = std::max(area.extent.height, height);
          },
          [](auto &&) {}));
      }
      get_meta(p_graphics_pass).render_area = area;
    }
  };
  for (const pass_base *p_pass : args.dep.get_passes())
    p_pass->visit(overloaded_t(graphics_pass_visitor, [](auto &&) {}));
}

} // namespace vkpp_rg_executor