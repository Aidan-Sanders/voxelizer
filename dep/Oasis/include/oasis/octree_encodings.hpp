#pragma once 
#ifndef OCTREE_ENCODINGS_HPP 
#define OCTREE_ENCODINGS_HPP

#include <concepts>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <bit> // popcount
#include "aabb.h"

class octree;
struct octree_node_t;

class octree_base 
{
protected:
  uint8_t m_levels = 0;
  size_t m_voxel_count = 0, 
         m_node_count = 0, 
         m_leaf_count = 0;
  
	aabb_t m_bbox;
	float m_root_side;

public:
  octree_base() = default;

  virtual ~octree_base() { };

  virtual void encode(const octree& tree) = 0;

  virtual bool serialize(const std::string filename) const = 0;

  virtual bool deserialize(const std::string& filename) = 0;
  
public:
  inline uint8_t level_count() const { return m_levels; }
  
  inline size_t voxel_count() const { return m_voxel_count; }
  
  inline size_t node_count() const { return m_node_count; }

  inline size_t leaf_count() const { return m_leaf_count; }  
};

// Uncompressed DAG
class udag : public octree_base 
{
  std::vector<octree_node_t> m_data;

  udag();
  
  ~udag();

  virtual void encode(const octree& tree);

  virtual bool serialize(const std::string filename) const;

  virtual bool deserialize(const std::string& filename);

  std::vector<octree_node_t> data() { return m_data; }
};

#include <glm/glm.hpp>

using Word = uint32_t;

// Compressed DAG
class svdag : public octree_base 
{
protected:
  std::vector<uint32_t> m_data; // compressed SVDAG
  
	aabb_t m_bbox;
	float m_root_side;
	uint32_t m_first_leaf_ptr;
	
public:
  svdag();
  
  ~svdag();

  virtual void encode(const octree& tree);

	octree decode();

	octree_node_t decode_node(Word index, int level);

  virtual bool serialize(const std::string filename) const;

  virtual bool deserialize(const std::string& filename);

  std::vector<uint32_t> data() { return m_data; }

   // GLM Support
	template <std::floating_point F, glm::qualifier Q = glm::defaultp>
	inline std::optional<uint32_t> traversal(glm::vec<3, F, Q> o,
	                                                  glm::vec<3, F, Q> d,
                                                    uint8_t depth) const;
};

class ussvdag : public octree_base 
{
protected:
  std::vector<Word> m_data;
	std::vector<Word> m_color_data;
  Word m_first_leaf_ptr;

public:
  ussvdag() {}

  ~ussvdag();

  virtual bool deserialize(const std::string& filename);

  virtual bool serialize(const std::string filename) const;

  virtual void encode(const octree& tree);

  void* get_data_ptr() const { return (void*) m_data.data(); }

  size_t get_data_size() const { return m_data.size() * sizeof(uint32_t); }

  virtual std::string get_description() const { return "USSVDAG. Encoded like [Kampe et al] paper, adding mirroring info to the header of each node."; }


  std::vector<uint32_t> data() { return m_data; }
	std::vector<uint32_t>& data_ref() { return m_data; }
	std::vector<uint32_t> color_data() { return m_color_data; } // new getter
	
  virtual int get_leaf_size() const { return 2; }


  inline uint32_t get_first_leaf_ptr() { return m_first_leaf_ptr; }
};





class ssvdag : public octree_base
{
protected:
  std::vector<uint8_t> m_data_leaves;
  std::vector<uint16_t> m_data_inner;
  std::vector<uint32_t> m_level_offsets;

  bool m_compute_compact_histogram_enabled;
  bool m_voxel_matrix_order_enabled;
  bool m_check_decode_enabled;

public:
  ssvdag();
  ~ssvdag();
  
  virtual bool deserialize(const std::string& filename);
  
  virtual bool serialize(const std::string filename) const;
  
  virtual void encode(const octree& tree);

  size_t get_data_size() const 
  {
    return m_data_inner.size() * sizeof(uint16_t) + 
           m_data_leaves.size() * sizeof(uint8_t) + 
           m_level_offsets.size() * sizeof(uint32_t);
  }

  virtual std::string get_description() const { return "USSVDAG. Encoded like [Kampe et al] paper, adding mirroring info to the header of each node."; }
  
	// Getters
  inline void* get_inner_nodes_data_ptr() const { return (void*) &m_data_inner[0]; }

  inline unsigned int get_inner_nodes_size() const { return (unsigned int) m_data_inner.size() * sizeof(uint16_t); }
  
  inline unsigned int get_n_inner_nodes() const { return (unsigned int) m_data_inner.size(); }
  
  inline void* get_leaf_nodes_data_ptr() const { return (void*) &m_data_leaves[0]; }
  
  inline unsigned int get_leaf_nodes_size() const { return (unsigned int) m_data_leaves.size() * sizeof(uint8_t); }
  
  inline void * get_level_offsets_ptr() const { return (void*) &m_level_offsets[0]; }
  
  inline unsigned int get_n_level_offsets() const { return (unsigned int) m_level_offsets.size(); }
  
  inline void expand_inner_buffer(unsigned int up_to) { m_data_inner.resize(up_to); }
  
  inline void compress_inner_buffer(unsigned int up_to) { m_data_inner.resize(up_to); }
};





template <std::floating_point F> inline static Word float_bits_to_word(F f) {
  static_assert(sizeof(F) == sizeof(Word));
  union {
    F f_;
    Word w_;
  } u;
  static_assert(sizeof(u) == sizeof(Word));
  u.f_ = f;
  return u.w_;
}

template <std::floating_point F> inline static F word_bits_to_float(Word w) {
  static_assert(sizeof(F) == sizeof(Word));
  union {
    F f_;
    Word w_;
  } u;
  static_assert(sizeof(u) == sizeof(Word));
  u.w_ = w;
  return u.f_;
}

template <std::floating_point F> inline static F fast_exp2(Word w) {
  static constexpr Word kFractionBits = std::numeric_limits<F>::digits - 1;
  static constexpr Word kExponentBias = std::numeric_limits<F>::max_exponent - 1;
  return word_bits_to_float<F>((kExponentBias + w) << kFractionBits);
}

	template <std::floating_point F, glm::qualifier Q>
	inline std::optional<uint32_t> svdag::traversal(glm::vec<3, F, Q> o,
	                                                         glm::vec<3, F, Q> d,
                                                           uint8_t depth) const {
		static_assert(std::numeric_limits<F>::is_iec559);

		using Vec3 = glm::vec<3, F, Q>;

		static constexpr F kEpsilon = std::numeric_limits<F>::epsilon();
		static constexpr std::size_t kStackSize = std::numeric_limits<F>::digits - 1; // Fraction bits

		std::array<Word, kStackSize> stack;

		o += F{1.5};

		d.x = glm::abs(d.x) > kEpsilon ? d.x : (d.x >= 0 ? kEpsilon : -kEpsilon);
		d.y = glm::abs(d.y) > kEpsilon ? d.y : (d.y >= 0 ? kEpsilon : -kEpsilon);
		d.z = glm::abs(d.z) > kEpsilon ? d.z : (d.z >= 0 ? kEpsilon : -kEpsilon);

		// Precompute the coefficients of tx(x), ty(y), and tz(z).
		// The octree is assumed to reside at coordinates [1, 2].
		Vec3 t_coef = F{1} / -glm::abs(d);
		Vec3 t_bias = t_coef * o;

		Word octant_mask = 0u;
		if (d.x > 0)
			octant_mask |= 1u, t_bias.x = F{3} * t_coef.x - t_bias.x;
		if (d.y > 0)
			octant_mask |= 2u, t_bias.y = F{3} * t_coef.y - t_bias.y;
		if (d.z > 0)
			octant_mask |= 4u, t_bias.z = F{3} * t_coef.z - t_bias.z;

		// Initialize the active span of t-values.
		F t_min = glm::max(glm::max(F{2} * t_coef.x - t_bias.x, F{2} * t_coef.y - t_bias.y), F{2} * t_coef.z - t_bias.z);
		F t_max = glm::min(glm::min(t_coef.x - t_bias.x, t_coef.y - t_bias.y), t_coef.z - t_bias.z);
		F h = t_max;
    t_min = glm::max(t_min, F{0});
		t_max = glm::min(t_max, F{2});


		//t_min = glm::max(t_min, F{1});
	  //t_max = glm::min(t_max, F{2});
    
    //t_min = glm::max(t_min, F{0});
		//t_max = glm::min(t_max, F{1});

		Word parent = 0u, child_bits = 0u;
		Vec3 pos = Vec3(F{1});

		Word idx = 0u;
		if (F{1.5} * t_coef.x - t_bias.x > t_min)
			idx |= 1u, pos.x = F{1.5};
		if (F{1.5} * t_coef.y - t_bias.y > t_min)
			idx |= 2u, pos.y = F{1.5};
		if (F{1.5} * t_coef.z - t_bias.z > t_min)
			idx |= 4u, pos.z = F{1.5};

		Word scale = kStackSize - 1;
		F scale_exp2 = 0.5; // exp2( scale - STACK_SIZE )

		const Word kLeafScale = kStackSize - depth;

		for (;;) {
			if (child_bits == 0u)
				child_bits = m_data[parent];

			// Determine maximum t-value of the cube by evaluating
			// tx(), ty(), and tz() at its corner.

			Vec3 t_corner = pos * t_coef - t_bias;
			F tc_max = glm::min(glm::min(t_corner.x, t_corner.y), t_corner.z);

			Word child_shift = idx ^ octant_mask; // permute child slots based on the mirroring
			Word child_mask = 1u << child_shift;

			if ((child_bits & child_mask) != 0 && t_min <= t_max) {
				// INTERSECT
				F half_scale_exp2 = scale_exp2 * 0.5;
				Vec3 t_center = half_scale_exp2 * t_coef + t_corner;

				if (scale <= kLeafScale || scale == -1) // leaf node
					break;

				// PUSH
				if (tc_max < h)
					stack[scale] = parent;
				h = tc_max;
        
        const int childPtrPos = std::popcount((child_bits & 0xFF) >> child_shift);
        parent = m_data[parent + childPtrPos];

        //parent = m_data[parent + std::popcount((child_bits & 0xFF) >> child_shift)];

				idx = 0u;
				--scale;
				scale_exp2 = half_scale_exp2;
				if (t_center.x > t_min)
					idx ^= 1u, pos.x += scale_exp2;
				if (t_center.y > t_min)
					idx ^= 2u, pos.y += scale_exp2;
				if (t_center.z > t_min)
					idx ^= 4u, pos.z += scale_exp2;

				child_bits = 0;

				continue;
			}

			// ADVANCE
			Word step_mask = 0u;
			if (t_corner.x <= tc_max)
				step_mask |= 1u, pos.x -= scale_exp2;
			if (t_corner.y <= tc_max)
				step_mask |= 2u, pos.y -= scale_exp2;
			if (t_corner.z <= tc_max)
				step_mask |= 4u, pos.z -= scale_exp2;

			// Update active t-span and flip bits of the child slot index.
			t_min = tc_max;
			idx ^= step_mask;

			// Proceed with pop if the bit flips disagree with the ray direction.
			if (idx & step_mask) {
				// POP
				// Find the highest differing bit between the two positions.
				Word differing_bits = 0;
				if (step_mask & 1u)
					differing_bits |= float_bits_to_word<F>(pos.x) ^ float_bits_to_word<F>(pos.x + scale_exp2);
				if (step_mask & 2u)
					differing_bits |= float_bits_to_word<F>(pos.y) ^ float_bits_to_word<F>(pos.y + scale_exp2);
				if (step_mask & 4u)
					differing_bits |= float_bits_to_word<F>(pos.z) ^ float_bits_to_word<F>(pos.z + scale_exp2);
				scale = glm::findMSB(differing_bits);
				if (scale >= kStackSize)
					break;
				scale_exp2 = fast_exp2<F>(scale - kStackSize);

				// Restore parent voxel from the stack.
				parent = stack[scale];

				// Round cube position and extract child slot index.
				Word shx = float_bits_to_word<F>(pos.x) >> scale;
				Word shy = float_bits_to_word<F>(pos.y) >> scale;
				Word shz = float_bits_to_word<F>(pos.z) >> scale;
				pos.x = word_bits_to_float<F>(shx << scale);
				pos.y = word_bits_to_float<F>(shy << scale);
				pos.z = word_bits_to_float<F>(shz << scale);
				idx = (shx & 1u) | ((shy & 1u) << 1u) | ((shz & 1u) << 2u);

				// Prevent same parent from being stored again and invalidate cached
				// child descriptor.
				h = F{0};
				child_bits = 0u;
			}
		}

    uint32_t octree_node_idx = (parent << 3) | (octant_mask ^ idx);

		// Undo mirroring of the coordinate system.
		if (octant_mask & 1u) pos.x = F{3} - scale_exp2 - pos.x;
		if (octant_mask & 2u) pos.y = F{3} - scale_exp2 - pos.y;
		if (octant_mask & 4u) pos.z = F{3} - scale_exp2 - pos.z;

    return octree_node_idx;
/*
		return scale < kStackSize && t_min <= t_max
		           ? std::optional<Vec3>{glm::clamp(o + t_min * d, pos, pos + scale_exp2) - F{1}}
		           : std::nullopt;
	*/}


#endif // OCTREE_ENCODINGS_HPP