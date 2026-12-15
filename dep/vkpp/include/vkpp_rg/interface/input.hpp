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

#ifndef VKPP_RG_RESOURCE_IO_HPP
#define VKPP_RG_RESOURCE_IO_HPP

#include <cassert>
#include <optional>

#include "alias.hpp"
#include "object.hpp"
#include "usage.hpp"

#include "vkpp/descriptor_set.hpp"
#include "vkpp/sampler.hpp"

namespace vkpp_rg::interface {

struct descriptor_index_t 
{
  uint32_t binding, array_element;
  inline auto operator<=>(const descriptor_index_t &r) const = default;
};

class image_input;
class buffer_input;

class input_base : public object_base 
{
private:
  alias_base m_input_alias{};
  usage m_usage{};
  VkPipelineStageFlags2 m_pipeline_stages{};
  std::optional<descriptor_index_t> m_opt_descriptor_index;

public:
  inline input_base(parent_t parent, const alias_base &input_alias, 
                    usage u, VkPipelineStageFlags2 pipeline_stages,
                   std::optional<descriptor_index_t> opt_descriptor_index)
  : object_base(parent), m_input_alias{input_alias}, 
    m_usage{u}, m_pipeline_stages{pipeline_stages},
    m_opt_descriptor_index{opt_descriptor_index} {}
  
  inline ~input_base() override = default;
  
  inline usage get_usage() const { return m_usage; }
  
  inline VkPipelineStageFlags2 get_pipeline_stages() const { return m_pipeline_stages; }
  
  inline const auto &get_opt_descriptor_index() const { return m_opt_descriptor_index; }

  inline const alias_base &get_input_alias() const { return m_input_alias; }
  
  inline resource_type get_type() const { return m_input_alias.get_type(); }

  template <typename Visitor> 
  inline std::invoke_result_t<Visitor, image_input *> visit(Visitor &&visitor) const;
};

class image_input final : public input_base 
{
private:
  std::optional<uint32_t> m_opt_attachment_index{};
  vkpp::ptr<vkpp::sampler> m_sampler{};

public:
  inline image_input(parent_t parent, const image_alias_base &resource, 
                     usage u, VkPipelineStageFlags2 pipeline_stages)
  : input_base(parent, resource, u, pipeline_stages, std::nullopt) {}

  // Descriptor Index
  inline image_input(parent_t parent, const image_alias_base &resource, 
                     usage u, VkPipelineStageFlags2 pipeline_stages,
                     descriptor_index_t descriptor_index)
  : input_base(parent, resource, u, pipeline_stages, descriptor_index) {}
  
  inline image_input(parent_t parent, const image_alias_base &resource, 
                     usage u, VkPipelineStageFlags2 pipeline_stages,
                     descriptor_index_t descriptor_index, 
                     vkpp::ptr<vkpp::sampler> sampler)
  : input_base(parent, resource, u, pipeline_stages, descriptor_index), 
    m_sampler{std::move(sampler)} {}

  // Attachment Index
  inline image_input(parent_t parent, const image_alias_base &resource, 
                     usage u, VkPipelineStageFlags2 pipeline_stages,
                     uint32_t attachment_index)
  : input_base(parent, resource, u, pipeline_stages, std::nullopt), 
    m_opt_attachment_index{attachment_index} {}

  inline image_input(parent_t parent, const image_alias_base &resource, 
                     usage u, VkPipelineStageFlags2 pipeline_stages,
                     uint32_t attachment_index, descriptor_index_t descriptor_index)
  : input_base(parent, resource, u, pipeline_stages, descriptor_index),
    m_opt_attachment_index{attachment_index} {}

  inline ~image_input() final = default;

  inline const image_alias_base &get_input_alias() const 
  {
    return static_cast<const image_alias_base &>(input_base::get_input_alias());
  }

  inline static resource_type get_type() { return resource_type::k_image; }
  
  inline const auto &get_opt_attachment_index() const { return m_opt_attachment_index; }
  
  inline const auto &get_vk_sampler() const { return m_sampler; }
  
  inline auto get_output() const { return output_image_alias(this); }
};

class buffer_input final : public input_base 
{
public:
  inline buffer_input(parent_t parent, const buffer_alias_base &resource, 
                      usage u, VkPipelineStageFlags2 pipeline_stages)
  : input_base(parent, resource, u, pipeline_stages, std::nullopt) {}
  
  inline buffer_input(parent_t parent, const buffer_alias_base &resource, 
                      usage u, VkPipelineStageFlags2 pipeline_stages, 
                      descriptor_index_t descriptor_index)
  : input_base(parent, resource, u, pipeline_stages, descriptor_index) {}
  
  inline ~buffer_input() final = default;

  inline const buffer_alias_base &get_input_alias() const 
  {
    return static_cast<const buffer_alias_base &>(input_base::get_input_alias());
  }

  inline static resource_type get_type() { return resource_type::k_buffer; }

  inline auto get_output() const { return output_buffer_alias(this); }
};

template <typename Visitor> 
std::invoke_result_t<Visitor, image_input *> input_base::visit(Visitor &&visitor) const
{
  switch (get_type()) 
  {
  case resource_type::k_image:
    return visitor(static_cast<const image_input *>(this));
  case resource_type::k_buffer:
    return visitor(static_cast<const buffer_input *>(this));
  default:
    assert(false);
  }
  return visitor(static_cast<const buffer_input *>(nullptr));
}

} // namespace vkpp_rg::interface

#endif // VKPP_RG_RESOURCE_IO_HPP