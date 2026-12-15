#include "camera.hpp"
//#include <glad/gl.h>

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <imgui_internal.h>



std::shared_ptr<camera_vulkan> camera_vulkan::create(const vkpp::ptr<vkpp::device> &device, uint32_t frame_count) 
{
	std::shared_ptr<camera_vulkan> ret = std::make_shared<camera_vulkan>();
	ret->m_descriptor_pool = vkpp::descriptor_pool::create(device, frame_count, {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, frame_count}});
	{
		VkDescriptorSetLayoutBinding camera_binding = {};
		camera_binding.binding         = 0;
		camera_binding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		camera_binding.descriptorCount = 1;
		camera_binding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
		ret->m_descriptor_set_layout = vkpp::descriptor_set_layout::create(device, {camera_binding});
	}

	ret->m_descriptor_sets = vkpp::descriptor_set::create_multiple(
	  ret->m_descriptor_pool,
	  std::vector<vkpp::ptr<vkpp::descriptor_set_layout>>(frame_count, ret->m_descriptor_set_layout));
	ret->m_uniform_buffers.resize(frame_count);

	for (uint32_t i = 0; i < frame_count; ++i) 
  {
		ret->m_uniform_buffers[i] = vkpp::buffer::create(device, sizeof(uniform_data_t),
		                                                 VMA_ALLOCATION_CREATE_MAPPED_BIT |
                                                     VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
		                                                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
		ret->m_descriptor_sets[i]->update_uniform_buffer(ret->m_uniform_buffers[i], 0);
	}

	return ret;
}

void camera_vulkan::move_forward(float dist, float dir) 
{
	m_position.x += glm::sin(m_yaw + dir) * dist;
	m_position.z += glm::cos(m_yaw + dir) * dist;
}


void camera_vulkan::drag_control(glfw::window& wnd, double delta) 
{
	glm::dvec2 cur_pos;
	glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);

	if (!ImGui::GetCurrentContext()->NavWindow ||
	    (ImGui::GetCurrentContext()->NavWindow->Flags & ImGuiWindowFlags_NoBringToFrontOnFocus)) {
		auto speed = float(delta * m_speed);
		if (glfwGetKey(wnd, GLFW_KEY_W) == GLFW_PRESS)
			move_forward(speed, 0.0f);
		if (glfwGetKey(wnd, GLFW_KEY_A) == GLFW_PRESS)
			move_forward(speed, glm::pi<float>() * 0.5f);
		if (glfwGetKey(wnd, GLFW_KEY_D) == GLFW_PRESS)
			move_forward(speed, -glm::pi<float>() * 0.5f);
		if (glfwGetKey(wnd, GLFW_KEY_S) == GLFW_PRESS)
			move_forward(speed, glm::pi<float>());
		if (glfwGetKey(wnd, GLFW_KEY_SPACE) == GLFW_PRESS)
			m_position.y += speed;
		if (glfwGetKey(wnd, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
			m_position.y -= speed;

		if (glfwGetMouseButton(wnd, GLFW_MOUSE_BUTTON_LEFT)) {
			glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);
			float offset_x = float(cur_pos.x - m_last_mouse_pos.x) * m_sensitivity;
			float offset_y = float(cur_pos.y - m_last_mouse_pos.y) * m_sensitivity;

			m_yaw -= offset_x;
			m_pitch -= offset_y;

			m_pitch = glm::clamp(m_pitch, -glm::pi<float>() * 0.5f, glm::pi<float>() * 0.5f);
			m_yaw = glm::mod(m_yaw, glm::pi<float>() * 2);
		}
	}
	m_last_mouse_pos = cur_pos;
}

void camera_vulkan::control(glfw::window& wnd, float delta) 
{
	glm::dvec2 cur_pos;
	glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);

	if (!ImGui::GetCurrentContext()->NavWindow ||
	    (ImGui::GetCurrentContext()->NavWindow->Flags & ImGuiWindowFlags_NoBringToFrontOnFocus)) 
  {
		float speed = delta * m_speed;
		if (wnd.get_key(glfw::key_code::w) == GLFW_PRESS)
			move_forward(speed, 0.0f);
		
    if (wnd.get_key(glfw::key_code::a) == GLFW_PRESS)
      move_forward(speed, PIF * 0.5f);
		
    if (wnd.get_key(glfw::key_code::d) == GLFW_PRESS)
			move_forward(speed, -PIF * 0.5f);
		
    if (wnd.get_key(glfw::key_code::s) == GLFW_PRESS)
			move_forward(speed, PIF);
		
    if (wnd.get_key(glfw::key_code::space) == GLFW_PRESS)
			m_position.y += speed;
		
    if (wnd.get_key(glfw::key_code::left_shift) == GLFW_PRESS)
			m_position.y -= speed;

		if (glfwGetMouseButton(wnd, GLFW_MOUSE_BUTTON_LEFT)) 
    {
			glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);
			float offset_x = float(cur_pos.x - m_last_mouse_pos.x) * m_sensitivity;
			float offset_y = float(cur_pos.y - m_last_mouse_pos.y) * m_sensitivity;

			m_yaw -= offset_x;
			m_pitch -= offset_y;

			m_pitch = glm::clamp(m_pitch, -PIF * 0.5f, PIF * 0.5f);
			m_yaw = glm::mod(m_yaw, PIF * 2);
		}
	}
	m_last_mouse_pos = cur_pos;
}

void camera_vulkan::update_frame_uniform_buffer(uint32_t current_frame) const {
	m_uniform_buffers[current_frame]->update_data(fetch_uniform_data());
}

camera_opengl::camera_opengl()
{
	// Allocate buffer
	glGenBuffers(1, &m_uniform_buffer);
	glBindBuffer(GL_UNIFORM_BUFFER, m_uniform_buffer);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_data_t), nullptr, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, m_uniform_buffer); // Binding = 0 in GLSL
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

camera_opengl::~camera_opengl()
{
	if (m_uniform_buffer)
		glDeleteBuffers(1, &m_uniform_buffer);
}

void camera_opengl::upload_uniforms() 
{
	auto data = fetch_uniform_data();
	glBindBuffer(GL_UNIFORM_BUFFER, m_uniform_buffer);
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(uniform_data_t), &data);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
}


void camera_opengl::move_forward(float dist, float dir) 
{
	m_position.x += glm::sin(m_yaw + dir) * dist;
	m_position.z += glm::cos(m_yaw + dir) * dist;
}

void camera_opengl::control(glfw::window& wnd, float delta) 
{
	auto speed = float(delta * m_speed);
	if (wnd.get_key(glfw::key_code::w) == GLFW_PRESS)
		move_forward(speed, 0.0f);
	
	if (wnd.get_key(glfw::key_code::a) == GLFW_PRESS)
		move_forward(speed, glm::pi<float>() * 0.5f);
	
	if (wnd.get_key(glfw::key_code::d) == GLFW_PRESS)
		move_forward(speed, -glm::pi<float>() * 0.5f);

	if (wnd.get_key(glfw::key_code::s) == GLFW_PRESS)
		move_forward(speed, glm::pi<float>());
	
	if (wnd.get_key(glfw::key_code::space) == GLFW_PRESS)
		m_position.y += speed;
	
	if (wnd.get_key(glfw::key_code::left_shift) == GLFW_PRESS)
		m_position.y -= speed;

	glm::dvec2 cur_pos;
	glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);
	float offset_x = float(cur_pos.x - m_last_mouse_pos.x) * m_sensitivity;
	float offset_y = float(cur_pos.y - m_last_mouse_pos.y) * m_sensitivity;

	m_yaw -= offset_x;
	m_pitch -= offset_y;

	m_pitch = glm::clamp(m_pitch, -glm::pi<float>() * .5f, glm::pi<float>() * .5f);
	m_yaw = glm::mod(m_yaw, glm::pi<float>() * 2.f);

	int w, h;
	glfwGetWindowSize(wnd, &w, &h);
	glfwSetCursorPos(wnd, w * 0.5, h * 0.5);

	m_last_mouse_pos = {w * 0.5, h * 0.5};
}

void camera_opengl::drag_control(glfw::window& wnd, double delta) 
{
	glm::dvec2 cur_pos;
	glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);

	if (!ImGui::GetCurrentContext()->NavWindow ||
	    (ImGui::GetCurrentContext()->NavWindow->Flags & ImGuiWindowFlags_NoBringToFrontOnFocus)) {
		auto speed = float(delta * m_speed);
		if (glfwGetKey(wnd, GLFW_KEY_W) == GLFW_PRESS)
			move_forward(speed, 0.0f);
		if (glfwGetKey(wnd, GLFW_KEY_A) == GLFW_PRESS)
			move_forward(speed, glm::pi<float>() * 0.5f);
		if (glfwGetKey(wnd, GLFW_KEY_D) == GLFW_PRESS)
			move_forward(speed, -glm::pi<float>() * 0.5f);
		if (glfwGetKey(wnd, GLFW_KEY_S) == GLFW_PRESS)
			move_forward(speed, glm::pi<float>());
		if (glfwGetKey(wnd, GLFW_KEY_SPACE) == GLFW_PRESS)
			m_position.y += speed;
		if (glfwGetKey(wnd, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
			m_position.y -= speed;

		if (glfwGetMouseButton(wnd, GLFW_MOUSE_BUTTON_LEFT)) {
			glfwGetCursorPos(wnd, &cur_pos.x, &cur_pos.y);
			float offset_x = float(cur_pos.x - m_last_mouse_pos.x) * m_sensitivity;
			float offset_y = float(cur_pos.y - m_last_mouse_pos.y) * m_sensitivity;

			m_yaw -= offset_x;
			m_pitch -= offset_y;

			m_pitch = glm::clamp(m_pitch, -glm::pi<float>() * 0.5f, glm::pi<float>() * 0.5f);
			m_yaw = glm::mod(m_yaw, glm::pi<float>() * 2);
		}
	}
	m_last_mouse_pos = cur_pos;
}