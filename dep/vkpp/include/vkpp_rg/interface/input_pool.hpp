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

#pragma once

#ifndef VKPP_RG_INPUTPOOL_HPP
#define VKPP_RG_INPUTPOOL_HPP

#include "input.hpp"
#include "pool.hpp"

namespace vkpp_rg::interface 
{

template <typename Derived> 
class input_pool : public pool<Derived, variant<buffer_input, image_input>> 
{
private:
  using pool_base = pool<Derived, variant<buffer_input, image_input>>;

  template <typename InputType, typename... Args> 
  inline auto add_input(const pool_key &input_key, Args &&...args) 
  {
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_input_changed);
    return pool_base::template construct<InputType>(input_key, std::forward<Args>(args)...);
  }

  template <typename> friend class descriptor_input_slot;
  template <typename> friend class attachment_input_slot;

public:
  inline input_pool() = default;
  
  inline ~input_pool() override = default;

  inline const auto &get_input_pool_data() const 
  { 
    return pool_base::get_pool_data(); 
  }

protected:
  template <usage usage, 
            typename = std::enable_if_t<!k_usage_is_attachment<usage> 
                                     && !k_usage_is_descriptor<usage> 
                                     && k_usage_has_specified_pipeline_stages<usage> 
                                     && k_usage_for_buffer<usage>>>
  inline void add_input(const pool_key &input_key, 
                        const buffer_alias_base &buffer) 
  {
    add_input<buffer_input>(input_key, buffer, usage, k_usage_get_specified_pipeline_stages<usage>);
  }

  template <
    usage usage, VkPipelineStageFlags2 PipelineStageFlags,
    typename = std::enable_if_t<
      !k_usage_is_attachment<usage> 
      && !k_usage_is_descriptor<usage> 
      && !k_usage_has_specified_pipeline_stages<usage> 
      && (PipelineStageFlags 
        & k_usage_get_optional_pipeline_stages<usage>) == PipelineStageFlags 
      && k_usage_for_buffer<usage>>>
  inline void add_input(const pool_key &input_key, const buffer_alias_base &buffer) 
  {
    add_input<buffer_input>(input_key, buffer, usage, PipelineStageFlags);
  }

  template <usage usage,
    typename = std::enable_if_t<
         !k_usage_is_attachment<usage> 
      && !k_usage_is_descriptor<usage> 
      && k_usage_has_specified_pipeline_stages<usage> 
      && k_usage_for_image<usage>>>
  inline void add_input(const pool_key &input_key, 
                        const image_alias_base &image) 
  {
    add_input<image_input>(input_key, image, usage, 
                           k_usage_get_specified_pipeline_stages<usage>);
  }

  template <usage usage, VkPipelineStageFlags2 PipelineStageFlags,
    typename = std::enable_if_t<
         !k_usage_is_attachment<usage> 
      && !k_usage_is_descriptor<usage> 
      && !k_usage_has_specified_pipeline_stages<usage> 
      && (PipelineStageFlags 
        & k_usage_get_optional_pipeline_stages<usage>) == PipelineStageFlags 
      && k_usage_for_image<usage>>>
  inline void add_input(const pool_key &input_key, 
                        const image_alias_base &image) 
  {
    add_input<image_input>(input_key, image, usage, PipelineStageFlags);
  }

  template <typename InputType = input_base> 
  inline const InputType *get_input(const pool_key &input_key) const 
  {
    return pool_base::template get<InputType>(input_key);
  }

  inline output_buffer_alias make_buffer_output(const pool_key &input_key) const 
  {
    return pool_base::template get<buffer_input>(input_key)->get_output();
  }

  inline output_image_alias make_image_output(const pool_key &input_key) const 
  {
    return pool_base::template get<image_input>(input_key)->get_output();
  }

  inline void clear_inputs() 
  {
    input_pool::clear();
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_input_changed);
  }
};

template <typename Derived> 
class descriptor_input_slot 
{
private:
  template <typename InputType, typename... Args> 
  inline auto add_input(const pool_key &input_key, Args &&...args) 
  {
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_descriptor_changed);
    static_assert(std::is_base_of_v<input_pool<Derived>, Derived>);
    return static_cast<input_pool<Derived> *>(static_cast<Derived *>(this))->template add_input<InputType>(input_key, std::forward<Args>(args)...);
  }

  template <typename> friend class attachment_input_slot;

public:
  inline descriptor_input_slot() = default;
  inline ~descriptor_input_slot() = default;

protected:
  // Buffer don't specify pipeline stage
  template <usage usage,
    typename = std::enable_if_t<
        !k_usage_is_attachment<usage> 
      && k_usage_is_descriptor<usage> 
      && k_usage_has_specified_pipeline_stages<usage> 
      && k_usage_for_buffer<usage>>>
  inline void add_descriptor_input(descriptor_index_t index, 
                                   const pool_key &input_key, 
                                   const buffer_alias_base &buffer) 
  {
    add_input<buffer_input>(input_key, buffer, usage, k_usage_get_specified_pipeline_stages<usage>, index);
  }

  // Buffer specify pipeline stage
  template <usage usage, VkPipelineStageFlags2 PipelineStageFlags,
    typename = std::enable_if_t<
        !k_usage_is_attachment<usage> 
      && k_usage_is_descriptor<usage> 
      && !k_usage_has_specified_pipeline_stages<usage> 
      && (PipelineStageFlags 
        & k_usage_get_optional_pipeline_stages<usage>) == PipelineStageFlags 
      && k_usage_for_buffer<usage>>>
  inline void add_descriptor_input(descriptor_index_t index, 
                                   const pool_key &input_key, 
                                   const buffer_alias_base &buffer) 
  {
    add_input<buffer_input>(input_key, buffer, usage, PipelineStageFlags, index);
  }

  // Image don't specify pipeline stage
  template <usage usage,
    typename = std::enable_if_t<
        !k_usage_is_attachment<usage> 
      && usage != usage::k_sampled_image 
      && k_usage_is_descriptor<usage> 
      && k_usage_has_specified_pipeline_stages<usage> 
      && k_usage_for_image<usage>>>
  inline void add_descriptor_input(descriptor_index_t index, 
                                   const pool_key &input_key, 
                                   const image_alias_base &image) 
  {
    add_input<image_input>(input_key, image, usage, k_usage_get_specified_pipeline_stages<usage>, index);
  }

  // Image specify pipeline stage
  template <usage usage, VkPipelineStageFlags2 PipelineStageFlags,
    typename = std::enable_if_t<
        !k_usage_is_attachment<usage> 
      && usage != usage::k_sampled_image 
      && k_usage_is_descriptor<usage> 
      && !k_usage_has_specified_pipeline_stages<usage> 
      && (PipelineStageFlags 
        & k_usage_get_optional_pipeline_stages<usage>) == PipelineStageFlags 
      && k_usage_for_image<usage>>>
  inline void add_descriptor_input(descriptor_index_t index,
                                   const pool_key &input_key, 
                                   const image_alias_base &image) 
  {
    add_input<image_input>(input_key, image, usage, PipelineStageFlags, index);
  }

  // Image + sampler don't specify pipeline stage
  template <usage usage,
    typename = std::enable_if_t<usage == usage::k_sampled_image && k_usage_has_specified_pipeline_stages<usage> 
                             && k_usage_for_image<usage>>>
  inline void add_descriptor_input(descriptor_index_t index, 
                                   const pool_key &input_key, 
                                   const image_alias_base &image,
                                   const vkpp::ptr<vkpp::sampler> &sampler) 
  {
    add_input<image_input>(input_key, image, usage, k_usage_get_specified_pipeline_stages<usage>, index, sampler);
  }

  // Image + sampler specify pipeline stage
  template <usage usage, VkPipelineStageFlags2 PipelineStageFlags,
    typename = std::enable_if_t<
          usage == usage::k_sampled_image 
      && !k_usage_has_specified_pipeline_stages<usage> 
      && (PipelineStageFlags 
        & k_usage_get_optional_pipeline_stages<usage>) == PipelineStageFlags 
      && k_usage_for_image<usage>>>
  inline void add_descriptor_input(descriptor_index_t index, 
                                   const pool_key &input_key, 
                                   const image_alias_base &image,
                                   const vkpp::ptr<vkpp::sampler> &sampler) 
  {
    add_input<image_input>(input_key, image, usage, PipelineStageFlags, index, sampler);
  }
};

template <typename Derived> 
class attachment_input_slot 
{
private:
  template <typename InputType, template <typename> typename InputPoolBase, typename... Args>
  inline auto add_input(const pool_key &input_key, Args &&...args) 
  {
    static_cast<object_base *>(
      static_cast<Derived *>(this))->emit_event(event::k_attachment_changed);
    
    static_assert(std::derived_from<Derived, InputPoolBase<Derived>>);
    return static_cast<InputPoolBase<Derived> *>(static_cast<Derived *>(this))->template add_input<InputType>(input_key, std::forward<Args>(args)...);
  }

public:
  inline attachment_input_slot() = default;
  inline ~attachment_input_slot() = default;

protected:
  template <usage usage, typename = std::enable_if_t<k_usage_is_color_attachment<usage>>>
  inline void add_color_attachment_input(uint32_t index, 
                                         const pool_key &input_key, 
                                         const image_alias_base &image) 
  {
    static_assert(k_usage_has_specified_pipeline_stages<usage>);
    add_input<image_input, input_pool>(input_key, image, usage, 
                                       k_usage_get_specified_pipeline_stages<usage>, index);
  }

  inline void add_input_attachment_input(uint32_t attachment_index, 
                                         descriptor_index_t descriptor_index,
                                        const pool_key &input_key, 
                                        const image_alias_base &image) 
  {
    static_assert(k_usage_has_specified_pipeline_stages<usage::k_input_attachment>);
    add_input<image_input, descriptor_input_slot>(
      input_key, image, usage::k_input_attachment,
      k_usage_get_specified_pipeline_stages<usage::k_input_attachment>,
      attachment_index, descriptor_index);
  }

  template <usage usage, typename = std::enable_if_t<k_usage_is_depth_attachment<usage>>>
  inline void add_depth_attachment_input(const pool_key &input_key, 
                                         const image_alias_base &image) 
  {
    static_assert(k_usage_has_specified_pipeline_stages<usage>);
    add_input<image_input, input_pool>(input_key, image, usage, 
                                       k_usage_get_specified_pipeline_stages<usage>);
  }
};

} // namespace vkpp_rg::interface

#endif // VKPP_INPUT_POOL_HPP