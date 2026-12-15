#include "oasis/octree_encodings.hpp"
#include "oasis/octree.hpp"
#include <fstream>
#include <spdlog/spdlog.h>

#include <iostream>
#include <random>

udag::udag() : octree_base() 
{
  m_data.clear();
}

udag::~udag() 
{
  m_data.clear();
  m_data.shrink_to_fit();
}

void udag::encode(const octree& tree) 
{
  // TODO: convert octree nodes which is storing node levels + node indexes
  // into just node indexes
}

bool udag::serialize(const std::string filename) const
{
  std::ofstream ofs(filename, std::ios::binary);
  if (!ofs) {
    return false;
  }

  ofs.write(reinterpret_cast<const char*>(&m_levels), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(&m_node_count), sizeof(uint32_t));
  //ofs.write(reinterpret_cast<const char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = static_cast<uint32_t>(m_data.size());
  ofs.write(reinterpret_cast<const char*>(&count), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(m_data.data()), count * sizeof(uint32_t));

  return true;
}

bool udag::deserialize(const std::string& filename)
{
  std::ifstream ifs(filename, std::ios::binary);
  if (!ifs) {
    return false;
  }

  ifs.read(reinterpret_cast<char*>(&m_levels), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_node_count), sizeof(uint32_t));
  //ifs.read(reinterpret_cast<char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = 0;
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));

  m_data.resize(count);
  if (count > 0) {
    ifs.read(reinterpret_cast<char*>(m_data.data()), count * sizeof(uint32_t));
  }

  return ifs.good();
}




svdag::svdag() : octree_base() 
{
  m_data.clear();
}

svdag::~svdag() 
{
  m_data.clear();
  m_data.shrink_to_fit();
}

void svdag::encode(const octree& tree) 
{
  spdlog::info("Encoding to SVDAG");

  m_data.clear();
  m_data.reserve( tree.node_count());
  m_bbox        = tree.bbox();
  m_root_side   = tree.root_side();
  m_levels      = tree.level_count();
  m_voxel_count = tree.voxel_count();
  m_node_count  = tree.node_count();

  const node_data& octree_data = tree.data();

  std::vector<uint32_t> true_ptrs;
  uint32_t counter = 0;

  // Assemble list of absolute pointers in the single node list 
  // for nodes in all levels
  for (uint32_t level = 0; level < m_levels; ++level) 
  {
    for (uint32_t i = 0; i < octree_data[level].size(); ++i) 
    {
      true_ptrs.push_back(counter);
      counter += (level < m_levels - 1) ? octree_data[level][i].children_count() + 1u : 1u;
    }
  }

  m_first_leaf_ptr = counter;
  uint32_t level_size_acum = 0u;

  // Precompute level sizes to take into account a Node's childLevels attribute for encoding a multi-level encoded SVDAG
  std::vector<uint32_t> level_sizes_acum(m_levels);
  for (uint32_t level = 0; level < m_levels; ++level) 
  {
    uint32_t level_size = (uint32_t)octree_data[level].size();
    level_size_acum += level_size;
    level_sizes_acum[level] = level_size_acum;
  }

  level_size_acum = 0u;
  for (uint32_t level = 0; level < m_levels; ++level) 
  {
    uint32_t level_size = (uint32_t)octree_data[level].size();
    level_size_acum += level_size;
    for (uint32_t i = 0; i < level_size; ++i) 
    {
      const octree_node_t& n = octree_data[level][i];
      
      //if (tree.has_attributes()) 
      {
        //spdlog::info("ATTR ");
        int y = n.yuv[0], cr = n.yuv[1], cb = n.yuv[2];
			  float r, g, b;
        r = (int)n.yuv[0];// + 128;
			  g = (int)n.yuv[1];// + 128;
			  b = (int)n.yuv[2];// + 128;

			  // A node consists of a header node: The 8-bit bitmask 
        // (and experimenting with other 24 bits as attrs) 
			  uint32_t header_node_data = uint8_t(r) << 24 |
				                            uint8_t(g) << 16 |
				                            uint8_t(b) <<  8 |
				                            n.children_bitmask;

        m_data.push_back(header_node_data);
      }
      //else
      //  m_data.push_back(uint32_t(n.children_bitmask));

      if (m_data.size() < m_first_leaf_ptr) 
      {
        counter = 0u;
        for (int k = 7; k >= 0; --k) 
        {
          if (n.children[k] != std::numeric_limits<Word>::max() - 1u) 
          {
            // Multi level merging: Add pointer for potential different child levels
            size_t offset = n.children_levels[k] == 0 
                          ? 0 : level_sizes_acum[n.children_levels[k] - 1];
            //m_data.push_back(true_ptrs[n.children[k] + offset]);
            
            m_data.push_back(true_ptrs[n.children[k] + level_size_acum]);
            counter++;
          }
        }
      }
    }
  }
}

bool svdag::serialize(const std::string filename) const
{
  std::ofstream ofs(filename, std::ios::binary);
  if (!ofs) {
    return false;
  }

  ofs.write(reinterpret_cast<const char*>(m_bbox.min.data()), sizeof(float) * 3);
  ofs.write(reinterpret_cast<const char*>(m_bbox.max.data()), sizeof(float) * 3);
  ofs.write(reinterpret_cast<const char*>(&m_root_side), sizeof(float));

  ofs.write(reinterpret_cast<const char*>(&m_levels), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(&m_node_count), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = static_cast<uint32_t>(m_data.size());
  ofs.write(reinterpret_cast<const char*>(&count), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(m_data.data()), count * sizeof(uint32_t));

  return true;
}

bool svdag::deserialize(const std::string& filename)
{
  std::ifstream ifs(filename, std::ios::binary);
  if (!ifs) {
    return false;
  }

  ifs.read(reinterpret_cast<char*>(&m_levels), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_node_count), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = 0;
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));

  m_data.resize(count);
  if (count > 0) {
    ifs.read(reinterpret_cast<char*>(m_data.data()), count * sizeof(uint32_t));
  }

  return ifs.good();
  /*
  std::ifstream ifs(filename, std::ios::binary);
  if (!ifs) {
    return false;
  }

  ifs.read(reinterpret_cast<char*>(m_bbox.min.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(m_bbox.max.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(&m_root_side), sizeof(float));

  ifs.read(reinterpret_cast<char*>(&m_levels), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_node_count), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = 0;
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));

  m_data.resize(count);
  if (count > 0) {
    ifs.read(reinterpret_cast<char*>(m_data.data()), count * sizeof(uint32_t));
  }

  return ifs.good();
  */
}






octree_node_t svdag::decode_node(Word index, int level) 
{
	octree_node_t node;
	node.children_bitmask = (uint8_t)m_data[index];

  uint32_t header = m_data[index];
  float y = ((header & 0XFF000000) >> 24);
  float u = ((header & 0X00FF0000) >> 16);
  float v = ((header & 0X0000FF00) >>  8);
  node.yuv[0] = y; // Y
  node.yuv[1] = u; // U / Cr
  node.yuv[2] = v; // V / Cb


	if (level != m_levels - 1) 
	{
		int child_count = 0;
		for (int i = 0; i < 8; i++) 
		{
			if (node.has_child(7 - i)) 
			{
				node.children[7 - i] = m_data[index + child_count + 1];
				child_count++;
			}
		}
	}

	return node;
}

octree svdag::decode() 
{
	node_data data(m_levels);

	// loop over all encoded nodes & keep track of which level we're at manually
	int level = 0;

	std::vector<uint32_t> level_starts(m_levels, -1); // keep track of starting positions per level, starting at MAX_UINT
	level_starts[0] = 0;

	uint32_t num_ptrs = 0;
	std::vector<std::map<uint32_t, uint32_t>> num_ptrs_before_node(m_levels);

	printf("Decoding nodes...\n");
	for (uint32_t i = 0; i < m_data.size(); i++) 
	{
		if (level < (int) m_levels - 1 && i == level_starts[level + 1])
		{ // if the start of the next level has been reached, increment level
			level++;
			num_ptrs = 0;
		}
		auto n = decode_node(i, level);
		num_ptrs_before_node[level][i] = num_ptrs;
		data[level].push_back(n);

		if (level < m_levels - 1) 
		{
			i += n.children_count(); // skip forward for each child pointer
			for (int c = 0; c < 8; c++) 
			{ // update the start of the next level if an earlier child pointer can be found
				if (n.has_child(c)) 
				{
					level_starts[level + 1] = std::min(level_starts[level + 1], n.children[c]);
				}
			}
			num_ptrs += n.children_count();
		}
	}

	// After all nodes have been decoded, recreate the true pointers
	// By removing the number of numbers before each node from each pointer to that node
	// And subtracting the acum size to make them relative to the start of the level again
	printf("Updating pointers...\n");
	uint32_t acum_lev_size = 0;
	for (int level = 0; level < m_levels - 1; ++level) 
	{
		acum_lev_size += data[level].size();
		for (Word node_index = 0; node_index < data[level].size(); ++node_index) 
		{
			acum_lev_size += data[level][node_index].children_count();
		}

		for (Word node_index = 0; node_index < data[level].size(); ++node_index) 
		{
			auto *n = &data[level][node_index];
			for (int c = 0; c < 8; ++c) 
			{
				if (n->has_child(c)) 
				{
					n->children[c] -= acum_lev_size + num_ptrs_before_node[level + 1][n->children[c]];
				} 
				else 
				{
					n->children[c] = (std::numeric_limits<Word>::max() - 1u);
				}
			}
		}
	}
	
	statistics_t stats;
	stats.total_voxels         = m_voxel_count;
	stats.dag_node_count       = m_node_count;
	stats.last_level_dag_nodes = m_leaf_count;

  //std::cout << "Data Size: " << data.size() << "\n";

  std::cout << "AABB Min: (" 
            << m_bbox.min[0] << ", "
            << m_bbox.min[1] << ", "
            << m_bbox.min[2] << ")\n";

  std::cout << "AABB Max: (" 
            << m_bbox.max[0] << ", "
            << m_bbox.max[1] << ", "
            << m_bbox.max[2] << ")\n";

  std::cout << "Root Side: " << m_root_side << "\n";
  std::cout << "Total Voxels: " << m_voxel_count << "\n";
  std::cout << "DAG Node Count: " << m_node_count << "\n";
  std::cout << "Leaf Node Count: " << m_leaf_count << "\n";
  
	octree tree(data, m_bbox, m_root_side, m_levels, stats);
	return tree;
}





















ussvdag::~ussvdag() 
{
  m_data.clear();
  m_data.shrink_to_fit();
}

bool ussvdag::deserialize(const std::string& filename)
{
  std::ifstream ifs(filename, std::ios::binary);
  if (!ifs) {
    return false;
  }

  ifs.read(reinterpret_cast<char*>(m_bbox.min.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(m_bbox.max.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(&m_root_side), sizeof(float));

  ifs.read(reinterpret_cast<char*>(&m_levels), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_node_count), sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = 0;
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));
  m_data.resize(count);
  if (count > 0) {
    ifs.read(reinterpret_cast<char*>(m_data.data()), count * sizeof(uint32_t));
  }

  return ifs.good();
}

bool ussvdag::serialize(const std::string filename) const
{
  std::ofstream ofs(filename, std::ios::binary);
  if (!ofs) {
    return false;
  }

  ofs.write(reinterpret_cast<const char*>(m_bbox.min.data()), sizeof(float) * 3);
  ofs.write(reinterpret_cast<const char*>(m_bbox.max.data()), sizeof(float) * 3);
  ofs.write(reinterpret_cast<const char*>(&m_root_side), sizeof(float));

  ofs.write(reinterpret_cast<const char*>(&m_levels), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(&m_node_count), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(&m_first_leaf_ptr), sizeof(uint32_t));

  uint32_t count = static_cast<uint32_t>(m_data.size());
  ofs.write(reinterpret_cast<const char*>(&count), sizeof(uint32_t));
  ofs.write(reinterpret_cast<const char*>(m_data.data()), count * sizeof(uint32_t));
  ofs.close();

  return true;
}

void ussvdag::encode(const octree& tree)
{
  /*
  if (tree.get_state() != octree::S_SDAG) 
  {
    spdlog::error("FAILED! Octree is not in SDAG state");
    return;
  }
    */

  m_data.clear();
  m_data.reserve( tree.node_count());
  m_color_data.reserve( tree.node_count() );
  m_bbox        = tree.bbox();
  m_root_side   = tree.root_side();
  m_levels      = tree.level_count();
  m_voxel_count = tree.voxel_count();
  m_node_count  = tree.node_count();


  const node_data &octree_data = tree.data();

  std::vector<uint32_t> true_ptrs;
  uint32_t counter = 0;

  //m_clock = std::chrono::steady_clock::now();

  // Build child index mapping
  for (unsigned int lev = 0; lev < m_levels; ++lev) 
  {
    for (unsigned int i = 0; i < octree_data[lev].size(); ++i) 
    {
      true_ptrs.push_back(counter);
      counter += (lev < m_levels - 1) ? octree_data[lev][i].children_count() + 1 : 1;
    }
  }

  m_first_leaf_ptr = counter;
  unsigned int lev_size_acum = 0;

  for (unsigned int lev = 0; lev < m_levels; ++lev) 
  {
    unsigned int lev_size = (unsigned int)octree_data[lev].size();
    lev_size_acum += lev_size;
    for (unsigned int i = 0; i < lev_size; ++i) 
    {
      const octree_node_t &n = octree_data[lev][i];
      //------------------------------------------------------------
      // Pack header: [mirrorZ][mirrorY][mirrorX][childMask]
      //------------------------------------------------------------
      uint32_t node_header =
        n.children_mirrored_bitmask[2] << 24U |
        n.children_mirrored_bitmask[1] << 16U |
        n.children_mirrored_bitmask[0] << 8U  |
        n.children_bitmask;

      m_data.push_back(node_header);

      // Extract RGB (stored in n.yuv[] even though the name is wrong)
      uint8_t R = uint8_t(n.yuv[0]);
      uint8_t G = uint8_t(n.yuv[1]);
      uint8_t B = uint8_t(n.yuv[2]);

      // Print RGB for debugging
      //spdlog::info("Node RGB: R={} G={} B={}", R, G, B);

      // Pack into 0xRRGGBB
      uint32_t rgb = (uint32_t(R) << 16) | (uint32_t(G) << 8) | uint32_t(B);

      // Store into color buffer
      m_color_data.push_back(rgb);

      if (m_data.size() < m_first_leaf_ptr) 
      {
        counter = 0;
        for (int k = 7; k >= 0; --k) 
        {
          if (n.children[k] != std::numeric_limits<Word>::max() - 1u) 
          {
            m_data.push_back(true_ptrs[n.children[k] + lev_size_acum]);
            counter++;
          }
        }
          
      }
    }
  }

  //m_encoding_time = std::chrono::steady_clock::now() - m_clock;
}


ssvdag::ssvdag() 
{
  m_compute_compact_histogram_enabled = false;
  m_voxel_matrix_order_enabled = true;
  m_check_decode_enabled = true;
}

ssvdag::~ssvdag() 
{
  m_data_leaves.clear();
  m_data_leaves.shrink_to_fit();
  m_data_inner.clear();
  m_data_inner.shrink_to_fit();
  m_level_offsets.clear();
  m_level_offsets.shrink_to_fit();
}

bool ssvdag::deserialize(const std::string& filename)
{
  spdlog::info("* Loading SSVDAG {}... ", filename.c_str());
  std::ifstream ifs(filename, std::ios::in | std::ios::binary);
  if (!ifs.is_open()) 
  {
    spdlog::error("FAILED!!!");
    return false;
  }

  m_data_inner.clear();

  ifs.read(reinterpret_cast<char*>(m_bbox.min.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(m_bbox.max.data()), sizeof(float) * 3);
  ifs.read(reinterpret_cast<char*>(&m_root_side),      sizeof(float));
  ifs.read(reinterpret_cast<char*>(&m_levels),         sizeof(uint32_t));
  ifs.read(reinterpret_cast<char*>(&m_node_count),     sizeof(uint32_t));
  
  uint32_t count = 0;

  // Inner Nodes
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));
  m_data_inner.resize(count);
  if (count > 0)
    ifs.read(reinterpret_cast<char*>(m_data_inner.data()), count * sizeof(uint16_t));
  count = 0;

  // Leaves
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));
  m_data_leaves.resize(count);
  if (count > 0)
    ifs.read(reinterpret_cast<char*>(m_data_leaves.data()), count * sizeof(uint8_t));
  count = 0;

  // Level Offsets
  ifs.read(reinterpret_cast<char*>(&count), sizeof(uint32_t));
  m_level_offsets.resize(count);
  if (count > 0)
    ifs.read(reinterpret_cast<char*>(m_level_offsets.data()), count * sizeof(uint8_t));
  count = 0;

  spdlog::info("OK!");
  return true;
}

bool ssvdag::serialize(const std::string filename) const
{
  return true;
}

void ssvdag::encode(const octree& tree) {}