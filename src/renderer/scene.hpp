#pragma once
#ifndef OCTREE_SCENE_HPP
#define OCTREE_SCENE_HPP

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "oasis/aabb.h"

struct material_t
{
  std::string          name;
  std::string          texture;
  std::array<float, 3> diffuse_color;
  std::array<float, 3> spec_color;
  std::array<float, 3> ambient_color;
  float spec_coaf    = 1.0f;
  float transparancy = 1.0f;
};

struct texture_t 
{
  int width           = 0;
  int height          = 0;
  int channels        = 0;
  std::vector<uint8_t> data;
};

struct bone_weight_t 
{
  std::array<uint32_t, 4> bone_ids = {0};
  std::array<float, 4> weights = {0.0f};
};

struct animation_t 
{
  std::string name;
  double duration = 0.0;
  double ticks_per_second = 25.0;
};

struct indexed_tri_t 
{
  std::array<size_t, 3> v_idx;
  std::array<size_t, 3> tc_idx;
  std::array<size_t, 3> n_idx;
  size_t mat_idx;
};

struct scene_t
{
  aabb_t                             m_aabb;
  std::vector<std::array<float, 3>>  m_vertices;
  std::vector<std::array<float, 3>>  m_normals;
  std::vector<std::array<float, 2>>  m_tex_coords;
  std::vector<indexed_tri_t>         m_indexed_tri;
  std::vector<material_t>            m_materials;
  std::map<std::string, texture_t>   m_textures;

  std::vector<std::array<float, 3>>  m_triangles;

  std::vector<bone_weight_t>         m_bone_weights;
  std::map<std::string, uint32_t>    m_bone_name_to_index;
  std::vector<std::array<float, 16>> m_bone_offsets;

  std::vector<animation_t>           m_animations;
};

#endif // OCTREE_SCENE_HPP