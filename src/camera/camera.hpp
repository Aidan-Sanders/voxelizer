#pragma once

using GLuint = unsigned int;
#include <glad/gl.h>
//#include <glad/gl.h>
#include <glfw/glfw.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vkpp/buffer.hpp>
#include <vkpp/descriptor_set.hpp>

#define PIF 3.14159265358979323846f

// Base camera class: provides shared behavior for all camera types
class camera_base {
protected:
    glm::vec3 m_position{0.0f};
    float m_yaw{0.0f};
    float m_pitch{0.0f};
    float m_fov{glm::pi<float>() / 3.0f};
    float m_aspect_ratio{800.0f / 600.0f};
    float m_sensitivity{0.005f};
    float m_speed{0.1f};
    glm::dvec2 m_last_mouse_pos{0.0};

public:
    struct uniform_data_t {
        glm::vec4 m_position;
        glm::vec4 m_look;
        glm::vec4 m_side;
        glm::vec4 m_up;
    };

    virtual ~camera_base() = default;

    virtual void upload_uniforms() = 0;
    virtual void control(glfw::window& wnd, float delta) = 0;
    virtual void drag_control(glfw::window& wnd, double delta) = 0;
    virtual const std::shared_ptr<vkpp::descriptor_set_layout>& get_descriptor_set_layout() const = 0;
    virtual const vkpp::ptr<vkpp::descriptor_set>& get_frame_descriptor_set(uint32_t current_frame) const = 0; 

    uniform_data_t fetch_uniform_data() const {
        uniform_data_t data = {};

        glm::mat4 transform = glm::identity<glm::mat4>();
        transform = glm::rotate(transform, m_yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        transform = glm::rotate(transform, m_pitch, glm::vec3(-1.0f, 0.0f, 0.0f));

        float tan_fov = glm::tan(m_fov * 0.5f);
        glm::vec3 look = glm::normalize(glm::vec3(transform * glm::vec4(0, 0, 1, 0)));
        glm::vec3 side = glm::normalize(glm::vec3(transform * glm::vec4(1, 0, 0, 0))) * tan_fov * m_aspect_ratio;
        glm::vec3 up = glm::normalize(glm::cross(look, side)) * tan_fov;

        data.m_position = glm::vec4(m_position, 1.0);
        data.m_look = glm::vec4(look, 1.0);
        data.m_side = glm::vec4(side, 1.0);
        data.m_up = glm::vec4(up, 1.0);

        return data;
    }

    glm::vec3 position() const { return m_position; }
    float fov() const { return m_fov; }
    float aspect_ratio() const { return m_aspect_ratio; }
    void set_aspect_ratio(float ratio) { m_aspect_ratio = ratio; }
};

// Vulkan implementation of the camera
class camera_vulkan : public camera_base {
private:
    vkpp::ptr<vkpp::descriptor_pool> m_descriptor_pool;
    vkpp::ptr<vkpp::descriptor_set_layout> m_descriptor_set_layout;
    std::vector<vkpp::ptr<vkpp::buffer>> m_uniform_buffers;
    std::vector<vkpp::ptr<vkpp::descriptor_set>> m_descriptor_sets;

public:
    static std::shared_ptr<camera_vulkan> create(const std::shared_ptr<vkpp::device>& device, uint32_t frame_count);

    void move_forward(float dist, float dir);
    void control(glfw::window& wnd, float delta) override;
    void drag_control(glfw::window& wnd, double delta) override;

    void upload_uniforms() override {}
    void update_frame_uniform_buffer(uint32_t current_frame) const;

    const std::shared_ptr<vkpp::descriptor_set_layout>& get_descriptor_set_layout() const override { return m_descriptor_set_layout; }
    const vkpp::ptr<vkpp::descriptor_set>& get_frame_descriptor_set(uint32_t current_frame) const override { return m_descriptor_sets[current_frame]; }
  };

// OpenGL implementation of the camera
class camera_opengl : public camera_base {
private:
    GLuint m_uniform_buffer = 0;

public:
    camera_opengl();
    ~camera_opengl();

    void upload_uniforms() override;
    void move_forward(float dist, float dir);
    void control(glfw::window& wnd, float delta) override;
    void drag_control(glfw::window& wnd, double delta) override;

    const std::shared_ptr<vkpp::descriptor_set_layout>& get_descriptor_set_layout() const override { static std::shared_ptr<vkpp::descriptor_set_layout> null_ref; return null_ref; }

    const vkpp::ptr<vkpp::descriptor_set>& get_frame_descriptor_set(uint32_t current_frame) const override { static std::shared_ptr<vkpp::descriptor_set> null_ref; return null_ref; } 

  };
