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

#ifndef VKPP_RG_RESOURCE_HPP
#define VKPP_RG_RESOURCE_HPP

#include <vkpp/buffer_base.hpp>
#include <vkpp/command_buffer.hpp>
#include <vkpp/frame_manager.hpp>
#include <vkpp/image_view.hpp>

#include "alias.hpp"
#include "object.hpp"
#include "resource_type.hpp"

#include <cassert>
#include <cinttypes>
#include <type_traits>
#include <variant>

namespace vkpp_rg  {

enum class external_sync_type : uint8_t 
{
  k_custom,    // Sync with the stages and accesses (and layouts) specified
  k_last_frame // Sync with (Load) LastFrame's Resource (LastFrame can be in another RenderGraph)
};

} // namespace vkpp_rg

namespace vkpp_rg::interface {

enum class resource_state : uint8_t { k_managed, k_combined, k_external };

#define MAKE_RESOURCE_CLASS_VAL(Type, State) uint8_t(static_cast<uint8_t>(State) << 1u | static_cast<uint8_t>(Type))

enum class resource_class : uint8_t 
{
  k_managed_image        = MAKE_RESOURCE_CLASS_VAL(resource_type::k_image, resource_state::k_managed),
  k_external_image_base  = MAKE_RESOURCE_CLASS_VAL(resource_type::k_image, resource_state::k_external),
  k_combined_image       = MAKE_RESOURCE_CLASS_VAL(resource_type::k_image, resource_state::k_combined),

  k_managed_buffer       = MAKE_RESOURCE_CLASS_VAL(resource_type::k_buffer, resource_state::k_managed),
  k_external_buffer_base = MAKE_RESOURCE_CLASS_VAL(resource_type::k_buffer, resource_state::k_external),
  k_combined_buffer      = MAKE_RESOURCE_CLASS_VAL(resource_type::k_buffer, resource_state::k_combined),
};

inline constexpr resource_class make_resource_class(resource_type type, resource_state state) 
{
  return static_cast<resource_class>(MAKE_RESOURCE_CLASS_VAL(type, state));
}

inline constexpr resource_type get_resource_type(resource_class res_class) 
{
  return static_cast<resource_type>(uint8_t(static_cast<uint8_t>(res_class) & 1u));
}

inline constexpr resource_state get_resource_state(resource_class res_class) 
{
  return static_cast<resource_state>(uint8_t(static_cast<uint8_t>(res_class) >> 1u));
}

#undef MAKE_RESOURCE_CLASS_VAL

struct buffer_view_t 
{
  vkpp::ptr<vkpp::buffer_base> buffer;
  VkDeviceSize offset, size;
  vkpp::ptr<vkpp::device_object_base> data;
  inline auto operator<=>(const buffer_view_t &) const = default;
};

class managed_image;
class managed_buffer;
class resource_base : public object_base 
{
private:
  resource_class m_class{};

public:
  inline ~resource_base() override = default;
  
  inline resource_base(parent_t parent, resource_class resource_class) 
  : object_base(parent), m_class{resource_class} {}

  inline resource_type get_type() const { return get_resource_type(m_class); }
  
  inline resource_state get_state() const { return get_resource_state(m_class); }
  
  inline resource_class get_class() const { return m_class; }

  template <typename Visitor> 
  std::invoke_result_t<Visitor, managed_image *> visit(Visitor &&visitor) const;
};

class buffer_base : public resource_base 
{
public:
  inline constexpr resource_type get_type() const { return resource_type::k_buffer; }

  inline ~buffer_base() override = default;

  inline explicit buffer_base(parent_t parent, resource_state state)
  : resource_base(parent, make_resource_class(resource_type::k_buffer, state)) {}

  template <typename Visitor> 
  std::invoke_result_t<Visitor, managed_buffer *> inline visit(Visitor &&visitor) const;
  
  inline raw_buffer_alias alias() const { return raw_buffer_alias{this}; }

  inline const buffer_view_t &get_buffer_view() const 
  {
    return visit([](auto *buffer) -> const buffer_view_t & { return buffer->get_buffer_view(); });
  };
};

class image_base : public resource_base 
{
public:
  inline constexpr resource_type get_type() const { return resource_type::k_image; }

  inline ~image_base() override = default;
  
  inline explicit image_base(parent_t parent, resource_state state)
  : resource_base(parent, make_resource_class(resource_type::k_image, state)) {}

  template <typename Visitor> 
  std::invoke_result_t<Visitor, managed_image *> inline visit(Visitor &&visitor) const;
  
  inline raw_image_alias alias() const { return raw_image_alias{this}; }

  inline const vkpp::ptr<vkpp::image_view> &get_vk_image_view() const 
  {
    return visit([](auto *image) -> const vkpp::ptr<vkpp::image_view> & { 
      return image->get_vk_image_view(); 
      }
    );
  };
};

template <typename Derived> 
class image_attachment_info 
{
private:
  VkAttachmentLoadOp m_load_op{VK_ATTACHMENT_LOAD_OP_DONT_CARE};
  VkClearValue m_clear_value{};

public:
  inline image_attachment_info() = default;
  inline image_attachment_info(VkAttachmentLoadOp load_op, const VkClearValue &clear_value)
  : m_load_op{load_op}, m_clear_value{clear_value} 
  {
    static_assert(std::is_base_of_v<object_base, Derived>);
  }

  inline void set_load_op(VkAttachmentLoadOp load_op) 
  {
    if (m_load_op != load_op) 
    {
      m_load_op = load_op;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_image_load_op_changed);
    }
  }

  inline void set_clear_color_value(const VkClearColorValue &clear_color_value) 
  {
    m_clear_value.color = clear_color_value;
  }

  inline void set_clear_depth_stencil_value(const VkClearDepthStencilValue &clear_depth_stencil_value) 
  {
    m_clear_value.depthStencil = clear_depth_stencil_value;
  }

  inline VkAttachmentLoadOp get_load_op() const { return m_load_op; }
  
  inline const VkClearValue &get_clear_value() const { return m_clear_value; }
};

// External Resources
template <typename Derived> 
class external_resource_info 
{
private:
  VkPipelineStageFlags2 m_src_stages{VK_PIPELINE_STAGE_2_NONE}, 
                        m_dst_stages{VK_PIPELINE_STAGE_2_NONE};

  VkAccessFlags2 m_src_accesses{VK_ACCESS_2_NONE}, 
                 m_dst_accesses{VK_ACCESS_2_NONE};

  external_sync_type m_sync_type{external_sync_type::k_custom};

public:
  external_resource_info() {}
  
  inline VkPipelineStageFlags2 get_src_pipeline_stages() const { return m_src_stages; }
  
  inline void set_src_pipeline_stages(VkPipelineStageFlags2 src_stages) 
  {
    if (m_src_stages != src_stages) 
    {
      m_src_stages = src_stages;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_external_stage_changed);
    }
  }

  inline VkPipelineStageFlags2 get_dst_pipeline_stages() const { return m_dst_stages; }
  
  inline void set_dst_pipeline_stages(VkPipelineStageFlags2 dst_stages) 
  {
    if (m_dst_stages != dst_stages) 
    {
      m_dst_stages = dst_stages;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_external_stage_changed);
    }
  }

  inline VkAccessFlags2 get_src_access_flags() const { return m_src_accesses; }
  
  inline void set_src_access_flags(VkAccessFlags2 src_accesses) 
  {
    if (m_src_accesses != src_accesses) 
    {
      m_src_accesses = src_accesses;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_external_access_changed);
    }
  }

  inline VkAccessFlags2 get_dst_access_flags() const { return m_dst_accesses; }
  
  inline void set_dst_access_flags(VkAccessFlags2 dst_accesses) 
  {
    if (m_dst_accesses != dst_accesses) 
    {
      m_dst_accesses = dst_accesses;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_external_access_changed);
    }
  }

  inline external_sync_type get_sync_type() const { return m_sync_type; }
  
  inline void set_sync_type(external_sync_type sync_type) 
  {
    if (m_sync_type != sync_type) 
    {
      m_sync_type = sync_type;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_external_sync_changed);
    }
  }
};

class external_image_base : public image_base,
                            public image_attachment_info<external_image_base>,
                            public external_resource_info<external_image_base>
{
public:
  inline constexpr resource_state get_state() const { return resource_state::k_external; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_external_image_base; }

  virtual const vkpp::ptr<vkpp::image_view> &get_vk_image_view() const = 0;

  inline external_image_base(parent_t parent) : image_base(parent, resource_state::k_external) {}
  
  inline ~external_image_base() override = default;

private:
  VkImageLayout m_src_layout{VK_IMAGE_LAYOUT_UNDEFINED}, 
                m_dst_layout{VK_IMAGE_LAYOUT_GENERAL};

public:
  inline VkImageLayout get_src_layout() const { return m_src_layout; }
  
  inline void set_src_layout(VkImageLayout src_layout) 
  {
    if (m_src_layout != src_layout) 
    {
      m_src_layout = src_layout;
      emit_event(event::k_external_image_layout_changed);
    }
  }

  inline VkImageLayout get_dst_layout() const { return m_dst_layout; }
  
  inline void set_dst_layout(VkImageLayout dst_layout) 
  {
    if (m_dst_layout != dst_layout) 
    {
      m_dst_layout = dst_layout;
      emit_event(event::k_external_image_layout_changed);
    }
  }
};

class external_buffer_base : public buffer_base, 
                             public external_resource_info<external_buffer_base> 
{
public:
  inline constexpr resource_state get_state() const { return resource_state::k_external; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_external_buffer_base; }

  virtual const buffer_view_t &get_buffer_view() const = 0;

  inline static VkImageLayout get_src_layout() { return VK_IMAGE_LAYOUT_UNDEFINED; }
  
  inline static VkImageLayout get_dst_layout() { return VK_IMAGE_LAYOUT_UNDEFINED; }

  inline external_buffer_base(parent_t parent) : buffer_base(parent, resource_state::k_external) {}
  
  inline ~external_buffer_base() override = default;
};

// Managed Resources
template <typename Derived, typename SizeType> 
class managed_resource_info 
{
public:
  using size_func = std::function<SizeType(const VkExtent2D &)>;

private:
  SizeType m_size{};
  size_func m_size_func{};

public:
  inline std::variant<SizeType, size_func> get_size() const 
  {
    if (m_size_func)
      return m_size_func;
    return m_size;
  }
  
  template <typename... Args> 
  inline void set_size(Args &&...args) 
  {
    constexpr event k_resize_event = std::is_base_of_v<image_base, Derived> 
                                   ? event::k_image_resized 
                                   : event::k_buffer_resized;

    SizeType size(std::forward<Args>(args)...);
    m_size_func = nullptr;
    if (m_size != size) 
    {
      m_size = size;
      static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(k_resize_event);
    }
  }
  inline void set_size_func(const size_func &func) 
  {
    constexpr event k_resize_event = std::is_base_of_v<image_base, Derived> 
                                   ? event::k_image_resized 
                                   : event::k_buffer_resized;
    m_size_func = func;
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(k_resize_event);
  }
};

class managed_buffer final : public buffer_base, 
                             public managed_resource_info<managed_buffer, VkDeviceSize> 
{
private:
  bool m_mapped{false};

public:
  inline constexpr resource_state get_state() const { return resource_state::k_managed; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_managed_buffer; }

  inline explicit managed_buffer(parent_t parent) : buffer_base(parent, resource_state::k_managed) {}

  inline managed_buffer(parent_t parent, VkDeviceSize size) 
  : buffer_base(parent, resource_state::k_managed) 
  {
    set_size(size);
  }

  ~managed_buffer() override = default;

  void set_mapped(bool mapped) 
  {
    if (m_mapped != mapped) 
    {
      m_mapped = mapped;
      emit_event(event::k_buffer_mapped_changed);
    }
  }

  inline bool is_mapped() const { return m_mapped; }

  const buffer_view_t &get_buffer_view() const;
  
  template <typename T> 
  inline T *get_mapped_data() { return static_cast<T *>(get_mapped_data()); }
  
  void *get_mapped_data() const;
};

class sub_image_size 
{
private:
  VkExtent3D m_extent{};
  uint32_t m_layers{}, m_base_mip_level{}, m_mip_levels{};

public:
  inline sub_image_size() = default;
  inline explicit sub_image_size(const VkExtent3D &extent, 
                                 uint32_t layers = 1,
                                 uint32_t base_mip_level = 0,
                                 uint32_t mip_levels = 1)
  : m_extent{extent}, 
    m_layers{layers}, 
    m_base_mip_level{base_mip_level}, 
    m_mip_levels{mip_levels} {}

  inline explicit sub_image_size(const VkExtent2D &extent_2d, 
                                 uint32_t layers = 1, 
                                 uint32_t base_mip_level = 0,
                                 uint32_t mip_levels = 1)
  : m_extent{extent_2d.width, extent_2d.height, 1}, m_layers{layers}, 
    m_base_mip_level{base_mip_level}, m_mip_levels{mip_levels} {}

  bool operator==(const sub_image_size &r) const 
  {
    return std::tie(m_extent.width, m_extent.height, m_extent.depth, m_layers, m_base_mip_level, m_mip_levels) ==
           std::tie(r.m_extent.width, r.m_extent.height, r.m_extent.depth, r.m_layers, r.m_base_mip_level,
                    r.m_mip_levels);
  }

  bool operator!=(const sub_image_size &r) const 
  {
    return std::tie(m_extent.width, m_extent.height, m_extent.depth, m_layers, m_base_mip_level, m_mip_levels) !=
           std::tie(r.m_extent.width, r.m_extent.height, r.m_extent.depth, r.m_layers, r.m_base_mip_level,
                    r.m_mip_levels);
  }

  inline const VkExtent3D &get_extent() const { return m_extent; }

  inline uint32_t get_base_mip_level() const { return m_base_mip_level; }

  inline uint32_t get_mip_levels() const { return m_mip_levels; }

  inline uint32_t get_array_layers() const { return m_layers; }

  inline VkExtent3D get_base_mip_extent() const 
  {
    return VkExtent3D{
        .width = std::max(m_extent.width >> m_base_mip_level, 1u),
        .height = std::max(m_extent.height >> m_base_mip_level, 1u),
        .depth = std::max(m_extent.depth >> m_base_mip_level, 1u),
    };
  }

  inline bool merge(const sub_image_size &r) 
  {
    if (m_layers == 0)
      *this = r;
    else 
    {
      if (std::tie(m_extent.width, m_extent.height, m_extent.depth) !=
          std::tie(r.m_extent.width, r.m_extent.height, r.m_extent.depth))
        return false;

      if (m_layers == r.m_layers && m_base_mip_level + m_mip_levels == r.m_base_mip_level)
        m_mip_levels += r.m_mip_levels; // Merge MipMap
      else if (m_base_mip_level == r.m_base_mip_level && m_mip_levels == r.m_mip_levels)
        m_layers += r.m_layers; // Merge Layer
      else
        return false;
    }
    return true;
  }
};

class managed_image final : public image_base,
                           public image_attachment_info<managed_image>,
                           public managed_resource_info<managed_image, sub_image_size> 
{
private:
  VkImageViewType m_view_type{};
  VkFormat m_format{};

public:
  inline constexpr resource_state get_state() const { return resource_state::k_managed; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_managed_image; }

  inline managed_image(parent_t parent, VkFormat format, 
                       VkImageViewType view_type = VK_IMAGE_VIEW_TYPE_2D)
  : image_base(parent, resource_state::k_managed) 
  {
    m_format = format;
    m_view_type = view_type;
    set_canvas_size();
  }
  ~managed_image() override = default;

  inline VkImageViewType get_view_type() const { return m_view_type; }
  
  inline VkFormat get_format() const { return m_format; }

  inline void set_size_2d(const VkExtent2D &extent_2d, 
                          uint32_t base_mip_level = 0, 
                          uint32_t mip_levels = 1) 
  {
    set_size(extent_2d, (uint32_t)1u, base_mip_level, mip_levels);
  }

  inline void set_size_2d_array(const VkExtent2D &extent_2d, 
                                uint32_t layer_count, 
                                uint32_t base_mip_level = 0,
                                uint32_t mip_levels = 1) 
  {
    set_size(extent_2d, layer_count, base_mip_level, mip_levels);
  }

  inline void set_size_3d(const VkExtent3D &extent_3d, 
                          uint32_t base_mip_level = 0, 
                          uint32_t mip_levels = 1) 
  {
    set_size(extent_3d, (uint32_t)1u, base_mip_level, mip_levels);
  }

  inline void set_canvas_size(uint32_t base_mip_level = 0, uint32_t mip_levels = 1) 
  {
    set_size_func([base_mip_level, mip_levels](const VkExtent2D &extent) 
    {
      return sub_image_size{extent, (uint32_t)1u, base_mip_level, mip_levels};
    });
  }

  const vkpp::ptr<vkpp::image_view> &get_vk_image_view() const;
};

class combined_image final : public image_base 
{
private:
  VkImageViewType m_view_type;
  std::vector<output_image_alias> m_images;

public:
  inline constexpr resource_state get_state() const { return resource_state::k_combined; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_combined_image; }

  inline VkImageViewType get_view_type() const { return m_view_type; }

  const vkpp::ptr<vkpp::image_view> &get_vk_image_view() const;

  inline combined_image(parent_t parent, VkImageViewType view_type, 
                        std::vector<output_image_alias> &&images)
  : image_base(parent, resource_state::k_combined), 
    m_images(std::move(images)), m_view_type(view_type) {}

  inline const std::vector<output_image_alias> &get_sub_aliases() const { return m_images; }
  
  ~combined_image() override = default;
};

class combined_buffer final : public buffer_base 
{
private:
  std::vector<output_buffer_alias> m_buffers;

public:
  inline constexpr resource_state get_state() const { return resource_state::k_combined; }
  
  inline constexpr resource_class get_class() const { return resource_class::k_combined_buffer; }

  const buffer_view_t &get_buffer_view() const;

  template <typename T> 
  inline T *get_mapped_data() { return static_cast<T *>(get_mapped_data()); }

  void *get_mapped_data() const;

  inline combined_buffer(parent_t parent, std::vector<output_buffer_alias> &&buffers)
  : buffer_base(parent, resource_state::k_combined), m_buffers(std::move(buffers)) {}

  inline const std::vector<output_buffer_alias> &get_sub_aliases() const { return m_buffers; }

  ~combined_buffer() override = default;
};

template <typename Visitor> 
std::invoke_result_t<Visitor, managed_image *> resource_base::visit(Visitor &&visitor) const 
{
  switch (m_class) 
  {
  case resource_class::k_managed_image:
    return visitor(static_cast<const managed_image *>(this));
  case resource_class::k_external_image_base:
    return visitor(static_cast<const external_image_base *>(this));
  case resource_class::k_combined_image:
    return visitor(static_cast<const combined_image *>(this));

  case resource_class::k_managed_buffer:
    return visitor(static_cast<const managed_buffer *>(this));
  case resource_class::k_external_buffer_base:
    return visitor(static_cast<const external_buffer_base *>(this));
  case resource_class::k_combined_buffer:
    return visitor(static_cast<const combined_buffer *>(this));
  }
  assert(false);
  return visitor(static_cast<const managed_image *>(nullptr));
}

template <typename Visitor> 
std::invoke_result_t<Visitor, managed_image *> image_base::visit(Visitor &&visitor) const 
{
  switch (get_state()) 
  {
  case resource_state::k_managed:
    return visitor(static_cast<const managed_image *>(this));
  case resource_state::k_external:
    return visitor(static_cast<const external_image_base *>(this));
  case resource_state::k_combined:
    return visitor(static_cast<const combined_image *>(this));
  }
  assert(false);
  return visitor(static_cast<const managed_image *>(nullptr));
}

template <typename Visitor> 
std::invoke_result_t<Visitor, managed_buffer *> buffer_base::visit(Visitor &&visitor) const 
{
  switch (get_state()) 
  {
  case resource_state::k_managed:
    return visitor(static_cast<const managed_buffer *>(this));
  case resource_state::k_external:
    return visitor(static_cast<const external_buffer_base *>(this));
  case resource_state::k_combined:
    return visitor(static_cast<const combined_buffer *>(this));
  default:
    assert(false);
  }
  return visitor(static_cast<const managed_buffer *>(nullptr));
}

template <typename T>
concept image_resource = std::derived_from<T, image_base>;

template <typename T>
concept buffer_resource = std::derived_from<T, buffer_base>;

template <typename T>
concept external_resource = std::derived_from<T, external_resource_info<T>>;

template <typename T>
concept managed_resource = std::same_as<T, managed_image> || std::same_as<T, managed_buffer>;

template <typename T>
concept combined_resource = std::same_as<T, combined_image> || std::same_as<T, combined_buffer>;

template <typename T>
concept internal_image = std::same_as<T, managed_image> || std::same_as<T, combined_image>;

template <typename T>
concept internal_buffer = std::same_as<T, managed_buffer> || std::same_as<T, combined_buffer>;

template <typename T>
concept internal_resource = internal_image<T> || internal_buffer<T>;

template <typename T>
concept attachment_image = std::derived_from<T, image_attachment_info<T>>;

} // namespace vkpp_rg::interface

#endif // VKPP_RG_RESOURCE_HPP 