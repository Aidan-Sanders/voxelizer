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

#ifndef VKPP_RENDER_PASS_HPP
#define VKPP_RENDER_PASS_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <memory>
#include <map>
#include <string>

namespace vkpp {

class render_pass_state;
class render_pass : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkRenderPass m_render_pass{VK_NULL_HANDLE};

public:
  static ptr<render_pass> create(const ptr<device> &device, const VkRenderPassCreateInfo &create_info);
  
  static ptr<render_pass> create(const ptr<device> &device, const VkRenderPassCreateInfo2 &create_info);
  
  static ptr<render_pass> create(const ptr<device> &device, const render_pass_state &state);

  VkRenderPass get_handle() const { return m_render_pass; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  ~render_pass() override;
};

class render_pass_state 
{
public:
  class subpass_attachment_handle 
  {
  private:
    render_pass_state *m_state_ptr;
    uint32_t m_subpass;

  public:
    subpass_attachment_handle(render_pass_state *state_ptr, uint32_t subpass)
    : m_state_ptr{state_ptr}, m_subpass{subpass} {}
    
    subpass_attachment_handle add_color_resolve_attachment(
      const char *attachment_str,
      VkImageLayout layout, 
      const char *resolve_attachment_str,
      VkImageLayout resolve_layout, 
      const char *generator_subpass_str,
      VkPipelineStageFlags generator_stage, 
      VkPipelineStageFlags use_stage,
      VkAccessFlags generator_access, 
      VkAccessFlags use_access,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT);
    
    inline subpass_attachment_handle add_color_attachment(
      const char *attachment_str, 
      VkImageLayout layout, 
      const char *generator_subpass_str,
      VkPipelineStageFlags generator_stage, 
      VkPipelineStageFlags use_stage,
      VkAccessFlags generator_access, 
      VkAccessFlags use_access,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return add_color_resolve_attachment(
        attachment_str, 
        layout, 
        nullptr, 
        VK_IMAGE_LAYOUT_UNDEFINED,
        generator_subpass_str, 
        generator_stage, 
        use_stage, 
        generator_access,
        use_access, 
        dependency_flag);
    }

    inline subpass_attachment_handle add_default_color_attachment(
      const char *attachment_str, 
      const char *generator_subpass_str,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return add_color_attachment(
        attachment_str, 
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
        generator_subpass_str,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 
        dependency_flag);
    }

    subpass_attachment_handle add_input_attachment(
      const char *attachment_str, 
      VkImageLayout layout,
      const char *generator_subpass_str,
      VkPipelineStageFlags generator_stage, 
      VkPipelineStageFlags use_stage,
      VkAccessFlags generator_access, 
      VkAccessFlags use_access,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT);
    
    inline subpass_attachment_handle add_default_input_attachment(
      const char *attachment_str, 
      const char *generator_subpass_str,
      VkPipelineStageFlags generator_stage, 
      VkPipelineStageFlags use_stage,
      VkAccessFlags generator_access, 
      VkAccessFlags use_access,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return add_input_attachment(
        attachment_str, 
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 
        generator_subpass_str,
        generator_stage, 
        use_stage, 
        generator_access, 
        use_access, 
        dependency_flag);
    }

    inline subpass_attachment_handle add_default_color_input_attachment(
      const char *attachment_str, 
      const char *generator_subpass_str,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return add_input_attachment(
        attachment_str, 
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 
        generator_subpass_str,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_SHADER_READ_BIT, 
        dependency_flag);
    }
    
    subpass_attachment_handle set_depth_stencil_attachment(
      const char *attachment_str, 
      VkImageLayout layout, 
      const char *src_subpass_str,
      VkPipelineStageFlags src_stage, 
      VkPipelineStageFlags use_stage,
      VkAccessFlags src_access, 
      VkAccessFlags use_access,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT);
    
    inline subpass_attachment_handle set_read_only_depth_stencil_attachment(
      const char *attachment_str, 
      const char *src_subpass_str,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return set_depth_stencil_attachment(
        attachment_str, 
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 
        src_subpass_str,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | 
        VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT, 
        dependency_flag);
    }

    inline subpass_attachment_handle set_read_write_depth_stencil_attachment(
      const char *attachment_str, 
      const char *src_subpass_str,
      VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT) {
      return set_depth_stencil_attachment(
        attachment_str, 
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 
        src_subpass_str,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | 
        VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | 
        VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | 
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
        dependency_flag);
    }
  };

private:
  std::map<std::string, uint32_t> m_subpass_map, m_attachment_map;
  
  uint32_t get_subpass(const char *subpass_str) const;
  
  uint32_t get_attachment(const char *attachment_str) const;
  
  std::vector<VkAttachmentDescription> m_attachment_descriptions;
  
  struct subpass_info_t 
  {
    std::vector<VkAttachmentReference> color_attachment_references, input_attachment_references, resolve_attachment_references;
    // TODO: preserve attachments?
    // std::vector<uint32_t> preserve_attachments;
    VkAttachmentReference depth_stencil_attachment_reference;
  };

  std::vector<subpass_info_t> m_subpass_infos;
  std::vector<VkSubpassDescription> m_subpass_descriptions;

  inline uint32_t get_subpass_count() const { return m_subpass_infos.size(); }
 
  inline uint32_t get_attachment_count() const { return m_attachment_descriptions.size(); }

  void insert_subpass_dependency(
    uint32_t src_subpass, 
    uint32_t dst_subpass, 
    VkPipelineStageFlags src_stage,
    VkPipelineStageFlags dst_stage, 
    VkAccessFlags src_access, 
    VkAccessFlags dst_access,
    VkDependencyFlags dependency_flag = VK_DEPENDENCY_BY_REGION_BIT);
  
  struct subpass_dependency_key_t 
  {
    uint32_t subpass_from, subpass_to;    
    VkDependencyFlags dependency_flag;
    
    inline bool operator==(const subpass_dependency_key_t &r) const 
    {
      return subpass_from == r.subpass_from && 
             subpass_to == r.subpass_to && 
             dependency_flag == r.dependency_flag;
    }

    inline bool operator<(const subpass_dependency_key_t &r) const 
    {
      return std::tie(subpass_from, subpass_to, dependency_flag) <
             std::tie(r.subpass_from, r.subpass_to, r.dependency_flag);
    }
  };
  
  std::map<subpass_dependency_key_t, uint32_t> m_subpass_dependency_indices;
  std::vector<VkSubpassDependency> m_subpass_dependencies;

public:
  void initialize(uint32_t subpass_count, uint32_t attachment_count);

  render_pass_state() = default;

  inline render_pass_state(uint32_t subpass_count, uint32_t attachment_count) 
  {
    initialize(subpass_count, attachment_count);
  }

  subpass_attachment_handle register_subpass(
    uint32_t subpass, 
    const char *subpass_str,
    VkSubpassDescriptionFlags flags = 0);
  
  void register_attachment(
    uint32_t attachment, 
    const char *attachment_str, 
    VkFormat format,
    VkImageLayout initial_layout, 
    VkImageLayout final_layout, 
    VkSampleCountFlagBits samples,
    VkAttachmentLoadOp load_op, 
    VkAttachmentStoreOp store_op,
    VkAttachmentLoadOp stencil_load_op = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
    VkAttachmentStoreOp stencil_store_op = VK_ATTACHMENT_STORE_OP_DONT_CARE);

  void add_extra_subpass_dependency(
    const char *src_subpass_str, 
    const char *dst_subpass_str,
    VkPipelineStageFlags src_stage, 
    VkPipelineStageFlags dst_stage,
    VkAccessFlags src_access, 
    VkAccessFlags dst_access,
    VkDependencyFlags dependency_flag);

  void pop_render_pass_create_info(VkRenderPassCreateInfo *info) const;
};

} // namespace vkpp

#endif // VKPP_RENDER_PASS_HPP