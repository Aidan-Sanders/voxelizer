#pragma once
#include <vector>
#include <fstream>
#include <iostream>
#include <cstdint>
#include <glm/glm.hpp>
#include "../camera/camera.hpp"

class encoded_ussvdag 
{
public:
  encoded_ussvdag() = default;
  ~encoded_ussvdag() = default;

  bool load(const std::string& filename) 
  {
    std::cout << "* Loading USSVDAG '" << filename << "'... " << std::flush;

    std::ifstream ifs(filename, std::ios::binary);
    if (!ifs) 
    {
      std::cout << "FAILED!!!\n";
      return false;
    }

    m_data.clear();

    // Read bounding box (2 vec3s)
    ifs.read(reinterpret_cast<char*>(&m_min), sizeof(glm::vec3));
    ifs.read(reinterpret_cast<char*>(&m_max), sizeof(glm::vec3));

    // Read metadata
    ifs.read(reinterpret_cast<char*>(&m_root_side), sizeof(uint32_t));
    ifs.read(reinterpret_cast<char*>(&m_levels), sizeof(uint32_t));
    ifs.read(reinterpret_cast<char*>(&m_node_count), sizeof(uint32_t));
    ifs.read(reinterpret_cast<char*>(&m_first_leaf_ptr), sizeof(uint32_t));

    uint32_t count = 0;
    ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));
    m_data.resize(count);
    ifs.read(reinterpret_cast<char*>(m_data.data()), count * sizeof(uint32_t));

    std::cout << "OK!\n";
    return true;
  }

  void* get_data_ptr() const 
  { 
    return reinterpret_cast<void*>(const_cast<uint32_t*>(m_data.data())); 
  }
  
  size_t get_data_size() const 
  { 
    return m_data.size() * sizeof(uint32_t); 
  }

  std::string get_description() const 
  {
    return "USSVDAG. Encoded like [Kampe et al] paper, adding mirroring info to the header of each node.";
  }

  inline uint32_t get_first_leaf_ptr() const 
  { 
    return m_first_leaf_ptr; 
  }

public:
  glm::vec3 m_min, m_max;
  uint32_t m_root_side = 0;
  uint32_t m_levels = 0;
  uint32_t m_node_count = 0;
  uint32_t m_first_leaf_ptr = 0;
  std::vector<uint32_t> m_data;
};

class octree_tracer_base {
public:
    virtual ~octree_tracer_base() = default;
    virtual void initialize() = 0;
    virtual void render() = 0;
};

constexpr int k_beam_size = 8; // beam block size
constexpr uint32_t get_beam_size(uint32_t x) 
{
  return (x + (k_beam_size - 1)) / k_beam_size;
}
