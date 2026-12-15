#include "scene_loader.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <string>

bool scene_loader::load(const std::string& filepath) 
{
  Assimp::Importer importer;
  importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

  const aiScene* aiscene = importer.ReadFile(filepath,
    aiProcess_Triangulate |
    aiProcess_FlipUVs);

  if (!aiscene || !aiscene->HasMeshes()) 
  {
    std::cerr << "Failed to load scene: " << filepath << std::endl;
    return false;
  }

  // Calculate bounding box
  m_scene.m_aabb.min = { std::numeric_limits<float>::max(),
                          std::numeric_limits<float>::max(),
                          std::numeric_limits<float>::max() };

  m_scene.m_aabb.max = { std::numeric_limits<float>::lowest(),
                          std::numeric_limits<float>::lowest(),
                          std::numeric_limits<float>::lowest() };

  load_materials(aiscene);
  load_meshes(aiscene);
  load_animations(aiscene);

  // Fix: pass directory instead of full path
  std::filesystem::path model_path(filepath);
  std::filesystem::path base_dir = model_path.parent_path();
  load_textures(base_dir.string());
      
  for (const std::array<float, 3>& v : m_scene.m_vertices) 
  {
    for (int i = 0; i < 3; ++i) 
    {
      m_scene.m_aabb.min[i] = std::min(m_scene.m_aabb.min[i], v[i]);
      m_scene.m_aabb.max[i] = std::max(m_scene.m_aabb.max[i], v[i]);
    }
  }
    
  return true;
}

void scene_loader::load_materials(const aiScene* aiscene)
{
  m_scene.m_materials.reserve(aiscene->mNumMaterials);

  for (unsigned i = 0; i < aiscene->mNumMaterials; ++i) 
  {
    aiMaterial* mat = aiscene->mMaterials[i];
    material_t material;

    aiString name;
    mat->Get(AI_MATKEY_NAME, name);
    material.name = name.C_Str();

    aiColor3D color;
    if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
      material.diffuse_color = { color.r, color.g, color.b };
    if (mat->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
      material.spec_color = { color.r, color.g, color.b };
    if (mat->Get(AI_MATKEY_COLOR_AMBIENT, color) == AI_SUCCESS)
      material.ambient_color = { color.r, color.g, color.b };

    float shininess;
    if (mat->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS)
      material.spec_coaf = shininess;

    float opacity;
    if (mat->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS)
      material.transparancy = opacity;

    aiString tex_path;
    if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &tex_path) == AI_SUCCESS)
      material.texture = tex_path.C_Str();

    spdlog::info("texture path: {}", tex_path.C_Str());

    m_scene.m_materials.push_back(std::move(material));
  }
}

void scene_loader::load_meshes(const aiScene* aiscene) 
{
  for (unsigned mesh_idx = 0; mesh_idx < aiscene->mNumMeshes; ++mesh_idx) 
  {
    const aiMesh* mesh = aiscene->mMeshes[mesh_idx];
    size_t base_vertex = m_scene.m_vertices.size();

    for (unsigned i = 0; i < mesh->mNumVertices; ++i) 
    {
      const aiVector3D& v = mesh->mVertices[i];
      m_scene.m_vertices.push_back({ v.x, v.y, v.z });

      for (int i = 0; i < 3; ++i) 
      {
        m_scene.m_aabb.min[i] = std::min(m_scene.m_aabb.min[i], v[i]);
        m_scene.m_aabb.max[i] = std::max(m_scene.m_aabb.max[i], v[i]);
      }

      if (mesh->HasNormals()) {
        const aiVector3D& n = mesh->mNormals[i];
        m_scene.m_normals.push_back({ n.x, n.y, n.z });
      }

      if (mesh->HasTextureCoords(0)) {
        const aiVector3D& tc = mesh->mTextureCoords[0][i];
        m_scene.m_tex_coords.push_back({ tc.x, tc.y });
      } 
      else 
      {
        m_scene.m_tex_coords.push_back({0.0f, 0.0f});
      }

      m_scene.m_bone_weights.emplace_back(); // init empty
    }

    std::vector<std::vector<std::pair<int, float>>> vertex_weights(mesh->mNumVertices);

    for (unsigned b = 0; b < mesh->mNumBones; ++b) {
      const aiBone* bone = mesh->mBones[b];
      std::string bone_name = bone->mName.C_Str();

      uint32_t bone_index = m_scene.m_bone_name_to_index.size();
      if (m_scene.m_bone_name_to_index.find(bone_name) == m_scene.m_bone_name_to_index.end()) {
        m_scene.m_bone_name_to_index[bone_name] = bone_index;

        const aiMatrix4x4& m = bone->mOffsetMatrix;
        std::array<float, 16> offset = {
          m.a1, m.a2, m.a3, m.a4,
          m.b1, m.b2, m.b3, m.b4,
          m.c1, m.c2, m.c3, m.c4,
          m.d1, m.d2, m.d3, m.d4
        };

        m_scene.m_bone_offsets.push_back(offset);
      }
      else 
      {
        bone_index = m_scene.m_bone_name_to_index[bone_name];
      }

      for (unsigned w = 0; w < bone->mNumWeights; ++w) {
        uint32_t vi = bone->mWeights[w].mVertexId;
        float weight = bone->mWeights[w].mWeight;
        vertex_weights[vi].emplace_back(bone_index, weight);
      }
    }

    for (unsigned i = 0; i < mesh->mNumVertices; ++i) {
      auto& weights = vertex_weights[i];
      std::sort(weights.begin(), weights.end(), [](auto& a, auto& b) { return a.second > b.second; });

      bone_weight_t bw{};
      float total_weight = 0.0f;
      for (int j = 0; j < std::min<int>(4, weights.size()); ++j) {
        bw.bone_ids[j] = weights[j].first;
        bw.weights[j] = weights[j].second;
        total_weight += weights[j].second;
      }
      if (total_weight > 0.0f) {
        for (auto& w : bw.weights)
          w /= total_weight;
        }
        m_scene.m_bone_weights[base_vertex + i] = bw;
      }

      for (unsigned i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        if (face.mNumIndices != 3) continue;

        indexed_tri_t tri;
        tri.v_idx = { base_vertex + face.mIndices[0],
                      base_vertex + face.mIndices[1],
                      base_vertex + face.mIndices[2] };
        tri.tc_idx = tri.v_idx;
        tri.n_idx  = tri.v_idx;
        tri.mat_idx = mesh->mMaterialIndex;
        m_scene.m_indexed_tri.push_back(tri);
      }
    }

    for (indexed_tri_t& i_tri : m_scene.m_indexed_tri) {
      if (i_tri.v_idx[0] < m_scene.m_vertices.size() &&
          i_tri.v_idx[1] < m_scene.m_vertices.size() &&
          i_tri.v_idx[2] < m_scene.m_vertices.size()) {
      m_scene.m_triangles.push_back(m_scene.m_vertices[i_tri.v_idx[0]]);
      m_scene.m_triangles.push_back(m_scene.m_vertices[i_tri.v_idx[1]]);
      m_scene.m_triangles.push_back(m_scene.m_vertices[i_tri.v_idx[2]]);
    }
  }
}

void scene_loader::load_animations(const aiScene* aiscene) 
{
  if (!aiscene->HasAnimations()) return;

  for (unsigned i = 0; i < aiscene->mNumAnimations; ++i) {
    const aiAnimation* anim = aiscene->mAnimations[i];
    animation_t anim_data;
    anim_data.name = anim->mName.C_Str();
    anim_data.duration = anim->mDuration;
    anim_data.ticks_per_second = anim->mTicksPerSecond > 0 ? anim->mTicksPerSecond : 25.0;
    m_scene.m_animations.push_back(std::move(anim_data));
  }
}

bool scene_loader::load_textures(const std::string& path) 
{
  for (const auto& material : m_scene.m_materials) 
  {
    if (material.texture.size() <= 3) 
      continue;

    const std::string& texture_name = material.texture;

    // Skip already loaded textures
    if (m_scene.m_textures.contains(texture_name)) 
      continue;

    std::string texture_path;
    if (std::filesystem::path(texture_name).is_absolute()) 
    {
      texture_path = texture_name;
    } 
    else 
    {
      texture_path = path + "/" + texture_name;
    }

    printf("Loading texture '%s' for material '%s'...\n",
            texture_name.c_str(), material.name.c_str());

    int width = 0, height = 0, channels = 0;
    unsigned char* img_data = stbi_load(texture_path.c_str(), &width, &height, &channels, 0);
    if (!img_data) {
      fprintf(stderr, "Failed to load texture: %s\n", texture_path.c_str());
      return false;
    }

    texture_t texture;
    texture.width = width;
    texture.height = height;
    texture.channels = channels;
    texture.data.assign(img_data, img_data + (width * height * channels));

    stbi_image_free(img_data);
    m_scene.m_textures.emplace(texture_name, std::move(texture));
  }

  return true;
}