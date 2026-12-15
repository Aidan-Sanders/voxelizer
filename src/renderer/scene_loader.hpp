#pragma once
#ifndef OCTREE_SCENE_LOADER_HPP
#define OCTREE_SCENE_LOADER_HPP

#include "scene.hpp"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/DefaultLogger.hpp>

#include <iostream>
#include <map>
#include <algorithm>
#include <filesystem>

#include <spdlog/spdlog.h>

class scene_loader
{
public:
  scene_t m_scene;

  bool load(const std::string& filepath);

private:
  void load_materials(const aiScene* aiscene);

  void load_meshes(const aiScene* aiscene);

  void load_animations(const aiScene* aiscene);

  bool load_textures(const std::string& path);
};

#endif // OCTREE_SCENE_LOADER_HPP