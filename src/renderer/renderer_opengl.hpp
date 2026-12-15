#pragma once
#include "renderer_backend.hpp"
#include "../shader_program.hpp"

class renderer_opengl : public renderer_backend {
public:
  ~renderer_opengl() override;

  bool initialize(glfw::window& wnd) override;
  void render(glfw::window& wnd, const float& delta) override;

private:
  void recreate_textures(GLuint& beam_tex, GLuint& framebuffer, int width, int height);

  uint32_t m_prev_width = 1, m_prev_height = 1;
  shader_program m_program, m_beam_program;
  GLuint m_ssbo = 0, m_beam_tex = 0, m_framebuffer = 0;

  int m_current_view_type = VIEW_ITERATIONS;
  bool m_beam_enable{false};
  int m_depth, m_beam_depth;
  float m_projection_factor;
  float m_projection_factor_scale = 1.0f;
  float m_projection_factor_bias = 0.0f;

  struct uniform_locations_t {
    bool m_is_beam = false;
    GLint uWidth = -1, uHeight = -1, uMaxLevel = -1, uProjectionFactor = -1;
    GLint uBeamSize = -1, uBeamEnable = -1, uViewType = -1;

    void cache(GLuint shader_handle, bool isBeam = false);
    void set(int width, int height, int maxLevel, float projFactor, bool beam_enable, int view_type);
  };

  uniform_locations_t m_frag_uniforms, m_beam_uniforms;
};
