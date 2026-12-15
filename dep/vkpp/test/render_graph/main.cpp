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

#include <cmath>
#include <iostream>

#include <vkpp/frame_manager.hpp>
#include <vkpp/glfw_helper.hpp>
#include <vkpp/imgui_helper.hpp>
#include <vkpp/imgui_renderer.hpp>
#include <vkpp/instance.hpp>
#include <vkpp/queue.hpp>

#include <vkpp_rg/render_graph.hpp>
#include <vkpp_rg/pass/imgui_pass.hpp>
#include <vkpp_rg/pass/image_blit_pass.hpp>
#include <vkpp_rg/resource/input_image.hpp>
#include <vkpp_rg/resource/swapchain_image.hpp>

constexpr uint32_t k_frame_count = 3;

class gaussian_blur_pass final : public vkpp_rg::pass_group_base 
{
private:
  // subpass
  template <const uint32_t _program_spv_[], std::size_t _program_size_>
  class gaussian_blur_subpass final : public vkpp_rg::graphics_pass_base 
  {
  private:
    vkpp::ptr<vkpp::graphics_pipeline> m_pipeline;

  public:
    inline gaussian_blur_subpass(vkpp_rg::parent parent, 
                                 vkpp_rg::image image, 
                                 VkFormat format)
    : vkpp_rg::graphics_pass_base(parent)
    {

      add_descriptor_input<vkpp_rg::usage::k_sampled_image, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT>(
			    {0}, {"in"}, image,
			    vkpp::sampler::create(
            get_render_graph_ptr()->get_device_ptr(), VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE));

      auto out_img = create_resource<vkpp_rg::managed_image>({"out"}, format);
      
      add_color_attachment_input<vkpp_rg::usage::k_color_attachment_w>(
        0, {"out"}, out_img->alias()
      );
    }

    inline auto get_image_output() { return make_image_output({"out"}); }

    inline vkpp::ptr<vkpp::graphics_pipeline> create_pipeline() const final 
    {
      auto pipeline_layout = vkpp::pipeline_layout::create(
        get_render_graph_ptr()->get_device_ptr(),
        {get_vk_descriptor_set_layout()}, {}
      );

      vkpp::graphics_pipeline_state_t pipeline_state = {};
      auto extent = get_render_graph_ptr()->get_canvas_size();
      pipeline_state.m_viewport_state.enable(
			    std::vector<VkViewport>{{0, 0, (float)extent.width, (float)extent.height}},
			    std::vector<VkRect2D>{{{0, 0}, extent}});

      pipeline_state.m_vertex_input_state.enable();
      pipeline_state.m_input_assembly_state.enable(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
      pipeline_state.m_multisample_state.enable(VK_SAMPLE_COUNT_1_BIT);
      pipeline_state.m_color_blend_state.enable(1, VK_FALSE);
      pipeline_state.m_rasterization_state.initialize(VK_POLYGON_MODE_FILL,
                                                      VK_FRONT_FACE_COUNTER_CLOCKWISE,
                                                      VK_CULL_MODE_FRONT_BIT);
      
      static constexpr uint32_t k_quad_vert_spv[] = {
#include "quad.vert.u32"
      };

      auto vert_shader_module = vkpp::shader_module::create(
        get_render_graph_ptr()->get_device_ptr(),
        k_quad_vert_spv, sizeof(k_quad_vert_spv)
      );

      auto frag_shader_module = vkpp::shader_module::create(
        get_render_graph_ptr()->get_device_ptr(),
        _program_spv_, _program_size_
      );

      std::vector<VkPipelineShaderStageCreateInfo> shader_stages = {
        vert_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_VERTEX_BIT),
        frag_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_FRAGMENT_BIT)
      };

      return vkpp::graphics_pipeline::create(pipeline_layout, 
                                             get_vk_render_pass(), 
                                             shader_stages, 
                                             pipeline_state, 
                                             get_subpass());
    }

    inline void cmd_execute(
      const vkpp::ptr<vkpp::command_buffer>& command_buffer) const final 
    {
      command_buffer->cmd_bind_pipeline(get_vk_pipeline());
      command_buffer->cmd_bind_descriptor_sets({get_vk_descriptor_set()}, get_vk_pipeline());
      command_buffer->cmd_draw(3, 1, 0, 0);
    }
  };

  inline static constexpr uint32_t k_blur_x_spv[] = {
#include "blur_x.frag.u32"
  };

	inline static constexpr uint32_t k_blur_y_spv[] = {
#include "blur_y.frag.u32"
  };

public:
	using blur_x_subpass = gaussian_blur_subpass<k_blur_x_spv, sizeof(k_blur_x_spv)>;
	using blur_y_subpass = gaussian_blur_subpass<k_blur_y_spv, sizeof(k_blur_y_spv)>;

  inline gaussian_blur_pass(vkpp_rg::parent parent, 
                            vkpp_rg::image image, 
                            VkFormat format)
	: vkpp_rg::pass_group_base(parent) 
  {
		auto blur_x_pass = create_pass<blur_x_subpass>({"blur_x"}, 
                                                 image, format);
		auto blur_y_pass = create_pass<blur_y_subpass>({"blur_y"}, 
                                                 blur_x_pass->get_image_output(), 
                                                 format);
	}

	inline auto get_image_output() 
  { 
    return get_pass<blur_y_subpass>({"blur_y"})->get_image_output(); 
  }
};


class dim_pass final : public vkpp_rg::graphics_pass_base {
private:
	float m_dim{0.99f};

public:
	inline dim_pass(vkpp_rg::parent parent, 
                  vkpp_rg::image image, 
                  VkFormat format) 
  : vkpp_rg::graphics_pass_base(parent) 
  {
		add_input_attachment_input(0, {0}, {"in"}, image);
		auto out_image = create_resource<vkpp_rg::managed_image>({"out"}, format);
		add_color_attachment_input<vkpp_rg::usage::k_color_attachment_w>(
      0, {"out"}, 
      out_image->alias());
	}

	inline vkpp::ptr<vkpp::graphics_pipeline> create_pipeline() const final 
  {
		// Not the best solution, just to test INPUT_ATTACHMENT
		auto pipeline_layout = vkpp::pipeline_layout::create(
      get_render_graph_ptr()->get_device_ptr(), 
      {get_vk_descriptor_set_layout()},
		  {{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(float)}});

		vkpp::graphics_pipeline_state_t pipeline_state = {};
		auto extent = get_render_graph_ptr()->get_canvas_size();
    pipeline_state.m_viewport_state.enable(
		  std::vector<VkViewport>{{0, 0, (float)extent.width, (float)extent.height}},
		  std::vector<VkRect2D>{{{0, 0}, extent}}
    );

		pipeline_state.m_vertex_input_state.enable();
		pipeline_state.m_input_assembly_state.enable(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		pipeline_state.m_multisample_state.enable(VK_SAMPLE_COUNT_1_BIT);
		pipeline_state.m_color_blend_state.enable(1, VK_FALSE);
    pipeline_state.m_rasterization_state.initialize(VK_POLYGON_MODE_FILL, 
                                                    VK_FRONT_FACE_COUNTER_CLOCKWISE,
		                                                VK_CULL_MODE_FRONT_BIT);

		static constexpr uint32_t k_quad_vert_spv[] = {
#include "quad.vert.u32"
		};

		static constexpr uint32_t k_dim_frag_spv[] = {
#include "dim.frag.u32"
		};

		auto vert_shader_module = vkpp::shader_module::create(
      get_render_graph_ptr()->get_device_ptr(), 
      k_quad_vert_spv, sizeof(k_quad_vert_spv)
    );
		
    auto frag_shader_module = vkpp::shader_module::create(
      get_render_graph_ptr()->get_device_ptr(), 
      k_dim_frag_spv, sizeof(k_dim_frag_spv)
    );
		
    std::vector<VkPipelineShaderStageCreateInfo> shader_stages = {
		  vert_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_VERTEX_BIT),
		  frag_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_FRAGMENT_BIT)
    };

		return vkpp::graphics_pipeline::create(
      pipeline_layout, get_vk_render_pass(), 
      shader_stages, pipeline_state, get_subpass());
	}

	inline void cmd_execute(
    const vkpp::ptr<vkpp::command_buffer>& command_buffer) const final 
  {
		command_buffer->cmd_bind_pipeline(get_vk_pipeline());
		command_buffer->cmd_bind_descriptor_sets({get_vk_descriptor_set()}, get_vk_pipeline());
		command_buffer->cmd_push_constants(get_vk_pipeline()->get_pipeline_layout_ptr(), 
                                       VK_SHADER_STAGE_FRAGMENT_BIT, 0,
		                                   sizeof(float), &m_dim);
		command_buffer->cmd_draw(3, 1, 0, 0);
	}

	inline auto get_image_output() { return make_image_output({"out"}); }
	
  inline void set_dim(float dim) { m_dim = dim; }
};

class render_graph final : public vkpp_rg::render_graph_base 
{
public:
	inline explicit render_graph(const vkpp::ptr<vkpp::frame_manager>& frame_manager)
	: vkpp_rg::render_graph_base(frame_manager->get_device_ptr()) 
  {
		auto format = VK_FORMAT_R32G32B32A32_SFLOAT;
		auto lf_image = create_resource<vkpp_rg::input_image>({"lf"});
		lf_image->set_load_op(VK_ATTACHMENT_LOAD_OP_LOAD);

		auto blur_pass    = create_pass<gaussian_blur_pass>({"blur_pass"}, 
                                                    lf_image->alias(), format);
		auto blur_pass2   = create_pass<gaussian_blur_pass>({"blur_pass2"}, 
                                                    blur_pass->get_image_output(), format);

		auto d_pass     = create_pass<dim_pass>({"dim_pass"}, 
                                          blur_pass2->get_image_output(), format);

		auto imgui_pass   = create_pass<vkpp_rg::imgui_pass>({"imgui_pass"}, 
                                                       d_pass->get_image_output());

		auto lf_copy_pass = create_pass<vkpp_rg::image_blit_pass>({"lf_blit_pass"}, 
                                                            imgui_pass->get_image_output(),
		                                                        lf_image->alias(), VK_FILTER_NEAREST);

		auto swapchain_image = create_resource<vkpp_rg::swapchain_image>(
      {"swapchain_image"}, frame_manager
    );
    swapchain_image->set_load_op(VK_ATTACHMENT_LOAD_OP_DONT_CARE);
		auto copy_pass = create_pass<vkpp_rg::image_blit_pass>({"blit_pass"}, 
                                                         imgui_pass->get_image_output(),
		                                                     swapchain_image->alias(), 
                                                         VK_FILTER_NEAREST);

		add_result({"final"}, copy_pass->get_dst_output());
		add_result({"lf"}, lf_copy_pass->get_dst_output());
	}

	inline void set_dim(float dim) 
  { 
    get_pass<dim_pass>({"dim_pass"})->set_dim(dim); 
  }
	
  inline void set_lf_image(const vkpp::ptr<vkpp::image_view>& image_view) 
  {
		get_resource<vkpp_rg::input_image>({"lf"})->set_vk_image_view(image_view);
	}
};

int main() 
{
  GLFWwindow *window = vkpp::glfw_create_window("Test", 640, 480, true);
  {
    vkpp::ptr<vkpp::device> device;
    vkpp::ptr<vkpp::queue> generic_queue;
    vkpp::ptr<vkpp::present_queue> present_queue;
    {
      auto instance        = vkpp::instance::create_with_glfw_extensions();
      auto surface         = vkpp::surface::create(instance, window);
      auto physical_device = vkpp::physical_device::fetch(instance)[0];
      device = vkpp::device::create(
        physical_device, vkpp::generic_present_queue_selector{
          &generic_queue, 
          surface, 
          &present_queue
        },
        physical_device->get_default_features(), 
        {
          VK_KHR_SWAPCHAIN_EXTENSION_NAME, 
          VK_KHR_SWAPCHAIN_EXTENSION_NAME
        }
      );
    }

    vkpp::imgui_init(window, vkpp::command_pool::create(generic_queue));

    auto frame_manager = vkpp::frame_manager::create(
      generic_queue, present_queue, false, k_frame_count, 
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | 
      VK_IMAGE_USAGE_TRANSFER_DST_BIT
    );

    vkpp::ptr<vkpp::image_view> lf_image_view = nullptr;

    vkpp::ptr<render_graph> render_graphs[k_frame_count];
    for (auto &rg : render_graphs)
      rg = vkpp::make_ptr<render_graph>(frame_manager);
    
    frame_manager->set_call_resize_func([&](const VkExtent2D &extent) 
    {
      lf_image_view = vkpp::image_view::create(
        vkpp::image::create_texture_2d(device, extent, 1, 
                                      VK_FORMAT_R32G32B32A32_SFLOAT,
                                      VK_IMAGE_USAGE_TRANSFER_DST_BIT | 
                                      VK_IMAGE_USAGE_SAMPLED_BIT),
                                      VK_IMAGE_VIEW_TYPE_2D
      );

      for (auto& rg : render_graphs)
        rg->set_lf_image(lf_image_view);

      auto command_buffer = vkpp::command_buffer::create(vkpp::command_pool::create(generic_queue));
      command_buffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
      command_buffer->cmd_pipeline_barrier(
        VK_PIPELINE_STAGE_NONE, 
        VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {},
        {
          lf_image_view->get_memory_barrier(
            VK_IMAGE_ASPECT_COLOR_BIT, 0, 
            VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED, 
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        }
      );

      command_buffer->cmd_clear_color_image(
        lf_image_view->get_image_ptr(), 
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VkClearColorValue{});

      command_buffer->end();

      auto fence = vkpp::fence::create(device);
      command_buffer->submit(fence);
      fence->wait();
    });

    float init_rgb[3] = {1.0f, 0.0f, 0.0f};
    float dim_level = 5.0;

    while (!glfwWindowShouldClose(window)) 
    {
      glfwPollEvents();

      vkpp::imgui_new_frame();
      ImGui::Begin("Config");
      ImGui::DragFloat("Dim Level", &dim_level, 0.1f, 1.0, 10.0);
      ImGui::ColorPicker3("Init Color", init_rgb);
      ImGui::End();
      
      ImGui::Begin("Test");
      ImGui::Text("%f", ImGui::GetIO().Framerate);
      ImGui::End();
      ImGui::Render();

      if (frame_manager->new_frame()) 
      {
        uint32_t image_index = frame_manager->get_current_image_index();
        uint32_t current_frame = frame_manager->get_current_frame();
        const auto& command_buffer = frame_manager->get_current_command_buffer();
        const auto& render_graph = render_graphs[current_frame];
        command_buffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
        render_graph->set_canvas_size(frame_manager->get_extent());
        render_graph->set_dim(1.0f - std::exp(-dim_level));
        render_graph->cmd_execute(command_buffer);
        command_buffer->end();
        frame_manager->render();
      }
    }
    frame_manager->wait_idle();
  }
  
  //frame_manager->wait_idle();
  //vkpp::imgui_release();
  glfwTerminate();
  return 0;
}
