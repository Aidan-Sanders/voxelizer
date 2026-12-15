#pragma once

static constexpr char VERTEX_SRC[] = R"glsl(
/*
 * Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
 
#version 460
void main() { gl_Position = vec4(vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0, 0.0, 1.0); }
)glsl";

static constexpr char FRAGMENT_SRC[] = R"glsl(
/*
 * Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#version 460 core

// Camera data (std140 UBO, binding 0)
layout(std140, binding = 0) uniform uuCamera {
  vec4 uPos;
  vec4 uLook;
  vec4 uSide;
  vec4 uUp;
};

// DAG node data (SSBO, binding 1)
layout(std430, binding = 1) readonly buffer uuDAGNodes {
  uint uDAG[];
};

uniform uint  uWidth;       // Viewport width in pixels
uniform uint  uHeight;      // Viewport height in pixels
uniform uint  uMaxLevel;    // Depth of the DAG
uniform int   uBeamEnable;  // Beam Optimization
uniform int   uViewType;    // Renderer view type
uniform float uProjFactor;  // Projection Factor

// Beam Optimization Texture
layout(binding = 2) uniform sampler2D uBeam;

// Output fragment color
out vec4 oColor;

/*
 *  Copyright (c) 2009-2011, NVIDIA Corporation
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions are met:
 *      * Redistributions of source code must retain the above copyright
 *        notice, this list of conditions and the following disclaimer.
 *      * Redistributions in binary form must reproduce the above copyright
 *        notice, this list of conditions and the following disclaimer in the
 *        documentation and/or other materials provided with the distribution.
 *      * Neither the name of NVIDIA Corporation nor the
 *        names of its contributors may be used to endorse or promote products
 *        derived from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 *  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 *  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *  DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 *  DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 *  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 *  ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *  SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// STACK_SIZE equals to the fraction bits of float
#define STACK_SIZE 23
uvec2 stack[STACK_SIZE];

bool DAG_RayMarch(in uint max_depth,
                  in const float proj_factor,
                  in const float proj_bias,
                  vec3 o, vec3 d,
                  out vec3 o_pos, 
                  out vec3 o_normal, 
                  out uint o_iter)
{
  uint iter = 0u;

  const float epsilon = uintBitsToFloat((127u - STACK_SIZE) << 23u); // exp2f(-STACK_SIZE)
  d.x = abs(d.x) > epsilon ? d.x : (d.x >= 0 ? epsilon : -epsilon);
	d.y = abs(d.y) > epsilon ? d.y : (d.y >= 0 ? epsilon : -epsilon);
	d.z = abs(d.z) > epsilon ? d.z : (d.z >= 0 ? epsilon : -epsilon);

  // Precompute inverse absolute direction and bias for t(x,y,z)
  vec3 inv_abs_d = 1.0 / abs(d);
  vec3 t_coef = -inv_abs_d;
  vec3 t_bias = t_coef * o;

  uint oct_mask = 0u;
  if (d.x > 0.0) { oct_mask ^= 1u; t_bias.x = 3.0 * t_coef.x - t_bias.x; }
  if (d.y > 0.0) { oct_mask ^= 2u; t_bias.y = 3.0 * t_coef.y - t_bias.y; }
  if (d.z > 0.0) { oct_mask ^= 4u; t_bias.z = 3.0 * t_coef.z - t_bias.z; }

  // Compute initial t_min and t_max ranges
  float t_min = max(max(2.0 * t_coef.x - t_bias.x,
                        2.0 * t_coef.y - t_bias.y),
                        2.0 * t_coef.z - t_bias.z);
  float t_max = min(min(t_coef.x - t_bias.x,
                        t_coef.y - t_bias.y),
                        t_coef.z - t_bias.z);
  t_min = max(t_min, 0.0);
  float h = t_max;

  uint parent = 0u;
  uint cur = 0u;
  uint mirror_mask = 0u;
  vec3 pos = vec3(1.0);
  uint idx = 0u;

  // Initialize pos and idx based on t_min
  if (1.5 * t_coef.x - t_bias.x > t_min) { idx ^= 1u; pos.x = 1.5; }
  if (1.5 * t_coef.y - t_bias.y > t_min) { idx ^= 2u; pos.y = 1.5; }
  if (1.5 * t_coef.z - t_bias.z > t_min) { idx ^= 4u; pos.z = 1.5; }

  uint scale = STACK_SIZE - 1u;
  float scale_exp2 = 0.5; // 2^(scale - STACK_SIZE)

  const uint leaf_level = max_depth;
  const uint leaf_scale = STACK_SIZE - leaf_level;

  while (iter++ < 2048u)
  {
    // Load node if needed
    cur = (cur != 0u) ? cur : uDAG[parent];

    // Calculate t_corner and tc_max
    vec3 t_corner = pos * t_coef - t_bias;
    float tc_max = min(min(t_corner.x, t_corner.y), t_corner.z);

    uvec3 child = uvec3(idx & 1u, (idx >> 1u) & 1u, (idx >> 2u) & 1u);
    
    child ^= uvec3(mirror_mask & 1u,
                  (mirror_mask >> 1u) & 1u,
                  (mirror_mask >> 2u) & 1u);

    child ^= uvec3(oct_mask & 1u, 
                  (oct_mask >> 1u) & 1u, 
                  (oct_mask >> 2u) & 1u);
    
    uint linear_idx = child.z + (child.y << 1u) + (child.x << 2u);

    if (((cur >> linear_idx) & 1u) != 0u && t_min <= t_max) 
    {
      // INTERSECT
      float half_scale_exp2 = scale_exp2 * 0.5;
      vec3 t_center = half_scale_exp2 * t_coef + t_corner;
      if (scale <= leaf_scale || scale_exp2 * proj_factor < tc_max + proj_bias)
				break;

      // PUSH
      if (tc_max < h) {
        stack[scale].x = parent;
        stack[scale].y = mirror_mask;
      }
      h = tc_max;

      // Fetch new parent node
	    parent = uDAG[parent + bitCount((cur & 0xFF) >> linear_idx)];
      mirror_mask ^= ((cur >> (8u + linear_idx)) & 1u)
                   | (((cur >> (16u + linear_idx)) & 1u) << 1u)
                   | (((cur >> (24u + linear_idx)) & 1u) << 2u);

      idx = 0u;
      --scale;
      scale_exp2 = half_scale_exp2;

      if (t_center.x > t_min) 
        idx ^= 1u, pos.x += scale_exp2;
      if (t_center.y > t_min) 
        idx ^= 2u, pos.y += scale_exp2;
      if (t_center.z > t_min) 
        idx ^= 4u, pos.z += scale_exp2;      

      cur = 0;
      continue;
    }

    // ADVANCE
    uint step_mask = 0u;
    if (t_corner.x <= tc_max) { step_mask ^= 1u; pos.x -= scale_exp2; }
    if (t_corner.y <= tc_max) { step_mask ^= 2u; pos.y -= scale_exp2; }
    if (t_corner.z <= tc_max) { step_mask ^= 4u; pos.z -= scale_exp2; }

    // Update active t-span and flip bits of the child slot index.
    t_min = tc_max;
    idx ^= step_mask;

    // Proceed with pop if the bit flips disagree with the ray direction.
    if ((idx & step_mask) != 0u) 
    {
      // POP
			// Find the highest differing bit between the two positions.
      uint differing_bits = 0u;
      if ((step_mask & 1u) != 0u) differing_bits |= floatBitsToUint(pos.x) ^ floatBitsToUint(pos.x + scale_exp2);
      if ((step_mask & 2u) != 0u) differing_bits |= floatBitsToUint(pos.y) ^ floatBitsToUint(pos.y + scale_exp2);
      if ((step_mask & 4u) != 0u) differing_bits |= floatBitsToUint(pos.z) ^ floatBitsToUint(pos.z + scale_exp2);

      scale = findMSB(differing_bits);
      if (scale >= STACK_SIZE)
        break;

      scale_exp2 = uintBitsToFloat((scale - STACK_SIZE + 127u) << 23u);
      
      // Restore parent voxel from the stack.
      parent = stack[scale].x;
      mirror_mask = stack[scale].y;

      // Round cube position and extract child slot index.
      const uint shx = floatBitsToUint(pos.x) >> scale;
      const uint shy = floatBitsToUint(pos.y) >> scale;
      const uint shz = floatBitsToUint(pos.z) >> scale;
      pos = vec3(uintBitsToFloat(shx << scale),
                 uintBitsToFloat(shy << scale),
                 uintBitsToFloat(shz << scale));
      idx = (shx & 1u) | ((shy & 1u) << 1u) | ((shz & 1u) << 2u);

      // Prevent same parent from being stored again and invalidate cached
			// child descriptor.
      h = 0.0;
      cur = 0;
    }
  }

  vec3 t_corner = t_coef * (pos + scale_exp2) - t_bias;

	vec3 norm = (t_corner.x > t_corner.y && t_corner.x > t_corner.z)
	                ? vec3(-1, 0, 0)
	                : (t_corner.y > t_corner.z ? vec3(0, -1, 0) : vec3(0, 0, -1));
	if ((oct_mask & 1u) == 0u) norm.x = -norm.x;
	if ((oct_mask & 2u) == 0u) norm.y = -norm.y;
	if ((oct_mask & 4u) == 0u) norm.z = -norm.z;

	// Undo mirroring of the coordinate system.
	if ((oct_mask & 1u) != 0u) pos.x = 3.0f - scale_exp2 - pos.x;
	if ((oct_mask & 2u) != 0u) pos.y = 3.0f - scale_exp2 - pos.y;
	if ((oct_mask & 4u) != 0u) pos.z = 3.0f - scale_exp2 - pos.z;

	// Output results.
	o_pos = clamp(o + t_min * d, pos, pos + scale_exp2);
	if (norm.x != 0)
		o_pos.x = norm.x > 0 ? pos.x + scale_exp2 + epsilon * 2 : pos.x - epsilon;
	if (norm.y != 0)
		o_pos.y = norm.y > 0 ? pos.y + scale_exp2 + epsilon * 2 : pos.y - epsilon;
	if (norm.z != 0)
		o_pos.z = norm.z > 0 ? pos.z + scale_exp2 + epsilon * 2 : pos.z - epsilon;
	
  o_normal = norm;
	o_iter = iter;

	return scale < STACK_SIZE && t_min <= t_max;
}

vec3 Camera_GenRay(vec2 coord) {
	coord = coord * 2.0 - 1.0;
	return normalize(vec3(uLook.x, uLook.y, uLook.z) - vec3(uSide.x, uSide.y, uSide.z) * coord.x -
	                 vec3(uUp.x, uUp.y, uUp.z) * coord.y);
}

vec3 Heat(in float x) { return sin(clamp(x, 0.0, 1.0) * 3.0 - vec3(1, 2, 3)) * 0.5 + 0.5; }

void main()
{
  vec2 coord = gl_FragCoord.xy / vec2(uWidth, uHeight);
  coord.y = 1.0 - coord.y;  // Flip Y - for OpenGL
  vec3 o = vec3(uPos.x, uPos.y, uPos.z), d = Camera_GenRay(coord);

  vec3 oPos, oNormal;
  uint oIter;
  bool oHit;

  if (uBeamEnable == 1)
  {
    float beam = textureLod(uBeam, coord, 0).r * 0.98;
    if (!isinf(beam)) 
      oHit = DAG_RayMarch(uMaxLevel, uProjFactor, 
                          beam, o + beam * d, 
                          d, oPos, oNormal, oIter);
  }
  else 
  {
    oHit = DAG_RayMarch(uMaxLevel, uProjFactor, 
                        0.0, o, d, oPos, oNormal, oIter);
  }

  if (!oHit)
  {
    oPos = vec3(1.0);
		oNormal = vec3(0.0);
  }

  vec3 color;
  if (uViewType == 0) 
  {
    // Iteration heatmap
    color = Heat(float(oIter) / 128.0);
  }
  else if (uViewType == 1) 
  {
    // Position visualization (centered around origin)
    color = oPos - 1.0;
  }
  else if (uViewType == 2) 
  {
    color = Heat(float(oIter) / 128.0);
  }
  else 
  {
    // Normal visualization
    color = oNormal * 0.5 + 0.5;
  }
  oColor = vec4(color, 1.0);
}

)glsl";

static constexpr char BEAM_FRAG_SRC[] = R"glsl(
/*
 * Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#version 460 core

// Camera data (std140 UBO, binding 0)
layout(std140, binding = 0) uniform uuCamera {
  vec4 uPos;
  vec4 uLook;
  vec4 uSide;
  vec4 uUp;
};

// DAG node data (SSBO, binding 1)
layout(std430, binding = 1) readonly buffer uuDAGNodes {
  uint uDAG[];
};

uniform uint  uWidth;       // Viewport width in pixels
uniform uint  uHeight;      // Viewport height in pixels
uniform uint  uMaxLevel;    // Depth of the DAG
uniform uint  uBeamSize;
uniform float uProjFactor;  // Projection Factor

out float oFragT;

/*
 *  Copyright (c) 2009-2011, NVIDIA Corporation
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions are met:
 *      * Redistributions of source code must retain the above copyright
 *        notice, this list of conditions and the following disclaimer.
 *      * Redistributions in binary form must reproduce the above copyright
 *        notice, this list of conditions and the following disclaimer in the
 *        documentation and/or other materials provided with the distribution.
 *      * Neither the name of NVIDIA Corporation nor the
 *        names of its contributors may be used to endorse or promote products
 *        derived from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 *  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 *  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *  DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 *  DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 *  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 *  ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *  SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
// STACK_SIZE equals to the fraction bits of float
#define STACK_SIZE 23
uvec2 stack[STACK_SIZE];

bool DAG_RayMarchCoarse(in const uint leaf_level, 
                        in const float proj_factor,
                        vec3 o, vec3 d,
                        out float o_t,
                        out float o_vox_scale)
{
  const float epsilon = uintBitsToFloat((127u - STACK_SIZE) << 23u); // exp2f(-STACK_SIZE)
  d.x = abs(d.x) > epsilon ? d.x : (d.x >= 0 ? epsilon : -epsilon);
	d.y = abs(d.y) > epsilon ? d.y : (d.y >= 0 ? epsilon : -epsilon);
	d.z = abs(d.z) > epsilon ? d.z : (d.z >= 0 ? epsilon : -epsilon);

  // Precompute inverse absolute direction and bias for t(x,y,z)
  vec3 inv_abs_d = 1.0 / abs(d);
  vec3 t_coef = -inv_abs_d;
  vec3 t_bias = t_coef * o;

  uint oct_mask = 0u;
  if (d.x > 0.0) { oct_mask ^= 1u; t_bias.x = 3.0 * t_coef.x - t_bias.x; }
  if (d.y > 0.0) { oct_mask ^= 2u; t_bias.y = 3.0 * t_coef.y - t_bias.y; }
  if (d.z > 0.0) { oct_mask ^= 4u; t_bias.z = 3.0 * t_coef.z - t_bias.z; }

  // Compute initial t_min and t_max ranges
  float t_min = max(max(2.0 * t_coef.x - t_bias.x,
                        2.0 * t_coef.y - t_bias.y),
                        2.0 * t_coef.z - t_bias.z);
  float t_max = min(min(t_coef.x - t_bias.x,
                        t_coef.y - t_bias.y),
                        t_coef.z - t_bias.z);
  t_min = max(t_min, 0.0);
  float h = t_max;

  uint parent = 0u;
  uint cur = 0u;
  uint mirror_mask = 0u;
  vec3 pos = vec3(1.0);
  uint idx = 0u;

  // Initialize pos and idx based on t_min
  if (1.5 * t_coef.x - t_bias.x > t_min) { idx ^= 1u; pos.x = 1.5; }
  if (1.5 * t_coef.y - t_bias.y > t_min) { idx ^= 2u; pos.y = 1.5; }
  if (1.5 * t_coef.z - t_bias.z > t_min) { idx ^= 4u; pos.z = 1.5; }

  uint scale = STACK_SIZE - 1u;
  float scale_exp2 = 0.5; // 2^(scale - STACK_SIZE)

  const uint leaf_scale = STACK_SIZE - leaf_level;

  while ( scale < STACK_SIZE )
  {
    // Load node if needed
    cur = (cur != 0u) ? cur : uDAG[parent];

    // Calculate t_corner and tc_max
    vec3 t_corner = pos * t_coef - t_bias;
    float tc_max = min(min(t_corner.x, t_corner.y), t_corner.z);

    uvec3 child = uvec3(idx & 1u, (idx >> 1u) & 1u, (idx >> 2u) & 1u);
    
    child ^= uvec3(mirror_mask & 1u,
                  (mirror_mask >> 1u) & 1u,
                  (mirror_mask >> 2u) & 1u);

    child ^= uvec3(oct_mask & 1u, 
                  (oct_mask >> 1u) & 1u, 
                  (oct_mask >> 2u) & 1u);
    
    uint linear_idx = child.z + (child.y << 1u) + (child.x << 2u);

    if (((cur >> linear_idx) & 1u) != 0u && t_min <= t_max) 
    {   
      // INTERSECT
      float half_scale_exp2 = scale_exp2 * 0.5;
      vec3 t_center = half_scale_exp2 * t_coef + t_corner;

      // LEAF NODE
      if (scale <= leaf_scale || scale_exp2 * proj_factor < tc_max)
				break;
     
      // PUSH
      if (tc_max < h) {
        stack[scale].x = parent;
        stack[scale].y = mirror_mask;
      }
      h = tc_max;

      // Fetch new parent node
	    parent = uDAG[parent + bitCount((cur & 0xFF) >> linear_idx)];
      mirror_mask ^= ((cur >> (8u + linear_idx)) & 1u)
                   | (((cur >> (16u + linear_idx)) & 1u) << 1u)
                   | (((cur >> (24u + linear_idx)) & 1u) << 2u);

      idx = 0u;
      --scale;
      scale_exp2 = half_scale_exp2;

      if (t_center.x > t_min) 
        idx ^= 1u, pos.x += scale_exp2;
      if (t_center.y > t_min) 
        idx ^= 2u, pos.y += scale_exp2;
      if (t_center.z > t_min) 
        idx ^= 4u, pos.z += scale_exp2;      

      cur = 0;
      continue;
    }

    // ADVANCE
    uint step_mask = 0u;
    if (t_corner.x <= tc_max) { step_mask ^= 1u; pos.x -= scale_exp2; }
    if (t_corner.y <= tc_max) { step_mask ^= 2u; pos.y -= scale_exp2; }
    if (t_corner.z <= tc_max) { step_mask ^= 4u; pos.z -= scale_exp2; }

    // Update active t-span and flip bits of the child slot index.
    t_min = tc_max;
    idx ^= step_mask;

    // Proceed with pop if the bit flips disagree with the ray direction.
    if ((idx & step_mask) != 0u) 
    {
      // POP
			// Find the highest differing bit between the two positions.
      uint differing_bits = 0u;
      if ((step_mask & 1u) != 0u) differing_bits |= floatBitsToUint(pos.x) ^ floatBitsToUint(pos.x + scale_exp2);
      if ((step_mask & 2u) != 0u) differing_bits |= floatBitsToUint(pos.y) ^ floatBitsToUint(pos.y + scale_exp2);
      if ((step_mask & 4u) != 0u) differing_bits |= floatBitsToUint(pos.z) ^ floatBitsToUint(pos.z + scale_exp2);

      scale = findMSB(differing_bits);
      if (scale >= STACK_SIZE)
        break;

      scale_exp2 = uintBitsToFloat((scale - STACK_SIZE + 127u) << 23u);
      
      // Restore parent voxel from the stack.
      parent = stack[scale].x;
      mirror_mask = stack[scale].y;

      // Round cube position and extract child slot index.
      const uint shx = floatBitsToUint(pos.x) >> scale;
      const uint shy = floatBitsToUint(pos.y) >> scale;
      const uint shz = floatBitsToUint(pos.z) >> scale;
      pos = vec3(uintBitsToFloat(shx << scale),
                 uintBitsToFloat(shy << scale),
                 uintBitsToFloat(shz << scale));
      idx = (shx & 1u) | ((shy & 1u) << 1u) | ((shz & 1u) << 2u);

      // Prevent same parent from being stored again and invalidate cached
			// child descriptor.
      h = 0.0;
      cur = 0;
    }
  }

  o_t = t_min;
	o_vox_scale = scale_exp2;
	return scale < STACK_SIZE && t_min <= t_max;
}

vec3 Camera_GenRay(vec2 coord) {
	coord = coord * 2.0 - 1.0;
	return normalize(vec3(uLook.x, uLook.y, uLook.z) - vec3(uSide.x, uSide.y, uSide.z) * coord.x -
	                 vec3(uUp.x, uUp.y, uUp.z) * coord.y);
}

void main() 
{
  vec2 coord = gl_FragCoord.xy / vec2(uWidth, uHeight) * uBeamSize;
	vec3 o = vec3(uPos.x, uPos.y, uPos.z), d = Camera_GenRay(coord);

 	float oT, oVoxScale;
  bool oHit = DAG_RayMarchCoarse(uMaxLevel, uProjFactor, o, d, oT, oVoxScale);
	oT = oHit ? max(oT - oVoxScale, 0.0) : uintBitsToFloat(0x7F800000u /* inf */);

	oFragT = oT;
}

)glsl";