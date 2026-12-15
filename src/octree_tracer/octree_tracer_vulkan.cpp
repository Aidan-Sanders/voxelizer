#include "octree_tracer_vulkan.hpp"

#include <vkpp/shader_module.hpp>

constexpr uint32_t k_quad_vert_spv[] = {
#include "spirv/quad.vert.u32"
};


bool octree_storage::empty() const { return m_buffer == nullptr; }

const vkpp::ptr<vkpp::buffer> &octree_storage::get_buffer() const { return m_buffer; }

const vkpp::ptr<vkpp::descriptor_set_layout> &octree_storage::get_descriptor_set_layout() const { return m_descriptor_set_layout; }

const vkpp::ptr<vkpp::descriptor_set> &octree_storage::get_descriptor_set() const { return m_descriptor_set; }

uint32_t octree_storage::get_level() const { return m_level; }


std::shared_ptr<octree_storage> octree_storage::create(const vkpp::ptr<vkpp::device> &device) 
{
	vkpp::ptr<octree_storage> ret = std::make_shared<octree_storage>();
	{
		VkDescriptorSetLayoutBinding octree_binding = {};
		octree_binding.binding = 0;
		octree_binding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		octree_binding.descriptorCount = 1;
		octree_binding.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
		ret->m_descriptor_set_layout = vkpp::descriptor_set_layout::create(device, {octree_binding});
	}
	ret->m_descriptor_pool = vkpp::descriptor_pool::create(device, 1, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
	ret->m_descriptor_set = vkpp::descriptor_set::create(ret->m_descriptor_pool, ret->m_descriptor_set_layout);
	return ret;
}

void octree_storage::upload(const std::shared_ptr<vkpp::command_pool> &command_pool, ussvdag& dag) {
  m_level = dag.level_count();
  VkDeviceSize buffer_size = dag.data_ref().size() * sizeof(uint32_t);

  // Create GPU buffer
  m_buffer = vkpp::buffer::create(
    command_pool->get_device_ptr(),
    buffer_size,
    0,
    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
  );

  // Create staging buffer and upload data
  auto staging_buffer = vkpp::buffer::create_staging(
    command_pool->get_device_ptr(),
    dag.data_ref().begin(), dag.data_ref().end()
  );

  // Create command buffer
  auto command_buffer = vkpp::command_buffer::create(
    command_pool,
    VK_COMMAND_BUFFER_LEVEL_PRIMARY
  );

  // Begin recording commands
  command_buffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  // Issue buffer copy
  VkBufferCopy copy_region = {};
  copy_region.srcOffset = 0;
  copy_region.dstOffset = 0;
  copy_region.size = buffer_size;

  command_buffer->cmd_copy(
    staging_buffer, 
    m_buffer, 
    std::vector<VkBufferCopy>{copy_region}
  );

  // End recording
  command_buffer->end();

	vkpp::ptr<vkpp::fence> fence = vkpp::fence::create(command_pool->get_device_ptr());

  // Submit and wait for completion
  command_buffer->submit(fence);
	fence->wait();

  // Update descriptor set
  m_descriptor_set->update_storage_buffer(
    m_buffer, 
    0
  );
  std::cout << "uploaded Octree" << std::endl;
}


void octree_tracer_vulkan::create_descriptor_pool(
  const vkpp::ptr<vkpp::device> &device, 
  uint32_t frame_count)
{
	m_descriptor_pool = vkpp::descriptor_pool::create(device, frame_count, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, frame_count}});
}

void octree_tracer_vulkan::create_layouts(const vkpp::ptr<vkpp::device> &device) 
{
	{
		VkDescriptorSetLayoutBinding beam_image_binding = {};
		beam_image_binding.binding         = 0;
		beam_image_binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		beam_image_binding.descriptorCount = 1;
		beam_image_binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
		m_descriptor_set_layout = vkpp::descriptor_set_layout::create(device, {beam_image_binding});
	}
	m_main_pipeline_layout = vkpp::pipeline_layout::create(device,
	  {
      m_octree_ptr->get_descriptor_set_layout(), 
      m_camera_ptr->get_descriptor_set_layout(),
	    m_descriptor_set_layout
    },
    {{VK_SHADER_STAGE_FRAGMENT_BIT, 0, 6 * sizeof(uint32_t) + 4 * sizeof(float)}});
	
  m_beam_pipeline_layout = vkpp::pipeline_layout::create(device, 
    {
      m_octree_ptr->get_descriptor_set_layout(), 
      m_camera_ptr->get_descriptor_set_layout()
    },
	  {{VK_SHADER_STAGE_FRAGMENT_BIT, 0, 3 * sizeof(uint32_t) + sizeof(float)}});
}

void octree_tracer_vulkan::create_frame_resources(const vkpp::ptr<vkpp::device> &device, uint32_t frame_count) 
{
	m_frame_resources.resize(frame_count);

	for (auto &i : m_frame_resources) 
  {
		i.m_beam_image = vkpp::image::create_texture_2d(device, 
      {get_beam_size(m_width), get_beam_size(m_height)}, 1,
      VK_FORMAT_R32_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
		i.m_beam_image_view  = vkpp::image_view::create(i.m_beam_image, VK_IMAGE_VIEW_TYPE_2D);
		i.m_beam_sampler     = vkpp::sampler::create(device, VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
		i.m_beam_framebuffer = vkpp::framebuffer::create(m_beam_render_pass, i.m_beam_image_view);
		i.m_descriptor_set   = vkpp::descriptor_set::create(m_descriptor_pool, m_descriptor_set_layout);
		i.m_descriptor_set->update_combined_image_sampler(i.m_beam_sampler, i.m_beam_image_view, 0);
	}
}

void octree_tracer_vulkan::create_main_graphics_pipeline(
  const vkpp::ptr<vkpp::render_pass> &render_pass,
  uint32_t subpass) 
{
	constexpr uint32_t k_octree_tracer_frag_spv[] = {
#include "spirv/tracer.frag.u32"
	};
	vkpp::ptr<vkpp::device> device = render_pass->get_device_ptr();

	vkpp::ptr<vkpp::shader_module> vert_shader_module, frag_shader_module;
	vert_shader_module = vkpp::shader_module::create(device, k_quad_vert_spv, sizeof(k_quad_vert_spv));
	frag_shader_module = vkpp::shader_module::create(device, k_octree_tracer_frag_spv, sizeof(k_octree_tracer_frag_spv));

	std::vector<VkPipelineShaderStageCreateInfo> shader_stages = {
    vert_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_VERTEX_BIT),
    frag_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_FRAGMENT_BIT)
  };

	vkpp::graphics_pipeline_state_t pipeline_state = {};
	pipeline_state.m_vertex_input_state.enable();
	pipeline_state.m_input_assembly_state.enable(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	pipeline_state.m_viewport_state.enable(1, 1);
	pipeline_state.m_rasterization_state.initialize(VK_POLYGON_MODE_FILL, VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_CULL_MODE_FRONT_BIT);
	pipeline_state.m_multisample_state.enable(VK_SAMPLE_COUNT_1_BIT);
	pipeline_state.m_color_blend_state.enable(1, VK_FALSE);
	pipeline_state.m_dynamic_state.enable({VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR});

	m_main_graphics_pipeline = vkpp::graphics_pipeline::create(m_main_pipeline_layout, render_pass, shader_stages, pipeline_state, subpass);
}

void octree_tracer_vulkan::create_beam_render_pass(const vkpp::ptr<vkpp::device> &device) 
{
	VkAttachmentDescription color_attachment = {};
	color_attachment.format          = VK_FORMAT_R32_SFLOAT;
	color_attachment.samples         = VK_SAMPLE_COUNT_1_BIT;
	color_attachment.loadOp          = VK_ATTACHMENT_LOAD_OP_CLEAR;
	color_attachment.storeOp         = VK_ATTACHMENT_STORE_OP_STORE;
	color_attachment.stencilLoadOp   = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	color_attachment.stencilStoreOp  = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	color_attachment.initialLayout   = VK_IMAGE_LAYOUT_UNDEFINED;
	color_attachment.finalLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	VkAttachmentReference color_attachment_ref = {};
	color_attachment_ref.attachment  = 0;
	color_attachment_ref.layout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpass = {};
	subpass.pipelineBindPoint        = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount     = 1;
	subpass.pColorAttachments        = &color_attachment_ref;
	subpass.pDepthStencilAttachment  = nullptr;

	VkSubpassDependency subpass_dependency = {};
	subpass_dependency.srcSubpass    = 0;
	subpass_dependency.dstSubpass    = VK_SUBPASS_EXTERNAL;
	subpass_dependency.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	subpass_dependency.dstStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	subpass_dependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	subpass_dependency.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

	VkRenderPassCreateInfo render_pass_info = {};
	render_pass_info.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	render_pass_info.attachmentCount = 1;
	render_pass_info.pAttachments    = &color_attachment;
	render_pass_info.subpassCount    = 1;
	render_pass_info.pSubpasses      = &subpass;
	render_pass_info.dependencyCount = 1;
	render_pass_info.pDependencies   = &subpass_dependency;

	m_beam_render_pass = vkpp::render_pass::create(device, render_pass_info);
}

void octree_tracer_vulkan::create_beam_graphics_pipeline(const vkpp::ptr<vkpp::device> &device) 
{
	constexpr uint32_t k_octree_tracer_beam_frag_spv[] = {
#include "spirv/tracer_beam.frag.u32"
	};
	vkpp::ptr<vkpp::shader_module> vert_shader_module, frag_shader_module;
	vert_shader_module = vkpp::shader_module::create(device, k_quad_vert_spv, sizeof(k_quad_vert_spv));
	frag_shader_module = vkpp::shader_module::create(device, k_octree_tracer_beam_frag_spv, sizeof(k_octree_tracer_beam_frag_spv));

	std::vector<VkPipelineShaderStageCreateInfo> shader_stages = {
    vert_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_VERTEX_BIT),
    frag_shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_FRAGMENT_BIT)
  };

	vkpp::graphics_pipeline_state_t pipeline_state = {};
	pipeline_state.m_vertex_input_state.enable();
	pipeline_state.m_input_assembly_state.enable(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	pipeline_state.m_viewport_state.enable(1, 1);
	pipeline_state.m_rasterization_state.initialize(VK_POLYGON_MODE_FILL, VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_CULL_MODE_FRONT_BIT);
	pipeline_state.m_multisample_state.enable(VK_SAMPLE_COUNT_1_BIT);
	pipeline_state.m_color_blend_state.enable(1, VK_FALSE);
	pipeline_state.m_dynamic_state.enable({VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR});

	m_beam_graphics_pipeline = vkpp::graphics_pipeline::create(m_beam_pipeline_layout, m_beam_render_pass, shader_stages, pipeline_state, 0);
}

std::shared_ptr<octree_tracer_vulkan> octree_tracer_vulkan::create(
  const std::shared_ptr<octree_storage> &octree,
  const std::shared_ptr<camera_base> &camera,
  const std::shared_ptr<vkpp::render_pass> &render_pass,
  uint32_t subpass, uint32_t frame_count) 
{
	std::shared_ptr<octree_tracer_vulkan> ret = std::make_shared<octree_tracer_vulkan>();
	ret->m_octree_ptr = octree;
	ret->m_camera_ptr = camera;

	std::shared_ptr<vkpp::device> device = render_pass->get_device_ptr();
	ret->create_descriptor_pool(device, frame_count);
	ret->create_layouts(device);
	ret->create_beam_render_pass(device);
	ret->create_frame_resources(device, frame_count);
	ret->create_main_graphics_pipeline(render_pass, subpass);
	ret->create_beam_graphics_pipeline(device);

	return ret;
}

void octree_tracer_vulkan::resize(uint32_t width, uint32_t height) 
{
	m_width = width;
	m_height = height;

	uint32_t beam_width = get_beam_size(m_width), beam_height = get_beam_size(m_height);
	if (m_frame_resources[0].m_beam_image->get_extent().width != beam_width ||
	    m_frame_resources[0].m_beam_image->get_extent().height != beam_height) 
  {
		for (auto &i : m_frame_resources) 
    {
			i.m_beam_image = vkpp::image::create_texture_2d(i.m_beam_image->get_device_ptr(), {beam_width, beam_height}, 1, VK_FORMAT_R32_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
			i.m_beam_image_view = vkpp::image_view::create(i.m_beam_image, VK_IMAGE_VIEW_TYPE_2D);
			i.m_beam_framebuffer = vkpp::framebuffer::create(m_beam_render_pass, i.m_beam_image_view);
			i.m_descriptor_set->update_combined_image_sampler(i.m_beam_sampler, i.m_beam_image_view, 0);
		}
	}
}

void octree_tracer_vulkan::cmd_beam_render_pass(
  const std::shared_ptr<vkpp::command_buffer> &command_buffer,
  uint32_t current_frame) const 
{
	if (!m_beam_enable)
		return;

	const auto &cur = m_frame_resources[current_frame];
	command_buffer->cmd_begin_render_pass(m_beam_render_pass, cur.m_beam_framebuffer, {{{0.0f, 0.0f, 0.0f, 1.0f}}});
	command_buffer->cmd_bind_pipeline(m_beam_graphics_pipeline);
	command_buffer->cmd_bind_descriptor_sets(
	  {
      m_octree_ptr->get_descriptor_set(), 
      m_camera_ptr->get_frame_descriptor_set(current_frame)
    },
	  m_beam_graphics_pipeline);

	uint32_t beam_width = get_beam_size(m_width), beam_height = get_beam_size(m_height);
	VkRect2D scissor = {};
	scissor.extent = {beam_width, beam_height};
	command_buffer->cmd_set_scissor({scissor});

	VkViewport viewport = {};
	viewport.width = beam_width;
	viewport.height = beam_height;
	command_buffer->cmd_set_viewport({viewport});

  float inv_2tan_half_fov = 1.0f / (2.0f * glm::tan(0.5f * m_camera_ptr->fov()));
	float screen_divisor = 1.0f;
	float screen_tolerance = 1.0f / (float(m_height) / screen_divisor);
	float projection_factor = inv_2tan_half_fov / screen_tolerance;
  
  uint32_t uint_push_constants[] = {m_width, m_height, m_octree_ptr->get_level(), k_beam_size};
	command_buffer->cmd_push_constants(m_beam_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 
                                     sizeof(uint_push_constants), uint_push_constants);
  
  float float_push_constants[] = {projection_factor};
  command_buffer->cmd_push_constants(m_beam_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 
                                     sizeof(uint_push_constants), sizeof(float_push_constants), 
                                     float_push_constants);

  float origin_size = exp2f(1.0f - m_octree_ptr->get_level());
	command_buffer->cmd_push_constants(m_beam_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(uint_push_constants), sizeof(float), &origin_size);
	command_buffer->cmd_draw(3, 1, 0, 0);
	command_buffer->cmd_end_render_pass();
}

void octree_tracer_vulkan::cmd_draw_pipeline(const std::shared_ptr<vkpp::command_buffer> &command_buffer, uint32_t current_frame) const 
{
	const auto &cur = m_frame_resources[current_frame];
	command_buffer->cmd_bind_pipeline(m_main_graphics_pipeline);
	command_buffer->cmd_bind_descriptor_sets(
	  {
      m_octree_ptr->get_descriptor_set(), 
      m_camera_ptr->get_frame_descriptor_set(current_frame),
	    cur.m_descriptor_set
    },
	  m_main_graphics_pipeline);

	VkRect2D scissor = {};
	scissor.extent = {m_width, m_height};
	command_buffer->cmd_set_scissor({scissor});
	
  VkViewport viewport = {};
	viewport.width = m_width;
	viewport.height = m_height;
	command_buffer->cmd_set_viewport({viewport});

  float inv_2tan_half_fov = 1.0f / (2.0f * glm::tan(0.5f * m_camera_ptr->fov()));
	float screen_divisor = 1.0f;
	float screen_tolerance = 1.0f / (float(m_height) / screen_divisor);
	float projection_factor = inv_2tan_half_fov / screen_tolerance;
  
  float float_push_constants[] = {projection_factor};

	uint32_t uint_push_constants[] = {
    m_width,       m_height, m_octree_ptr->get_level(), (uint32_t)m_viewtype,
    m_beam_enable, k_beam_size
  };

	command_buffer->cmd_push_constants(m_main_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
	                                   sizeof(uint_push_constants), uint_push_constants);

  command_buffer->cmd_push_constants(m_main_pipeline_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 
                                     sizeof(uint_push_constants), sizeof(float_push_constants), 
                                     float_push_constants);

	command_buffer->cmd_draw(3, 1, 0, 0);
}


void octree_tracer_vulkan::initialize() {
    // Put your Vulkan-specific initialization logic here.
}

void octree_tracer_vulkan::render() {
    // This function should record and submit commands to draw the scene.
}