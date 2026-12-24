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

#version 450

#define OCTREE_SET 0
#include "octree.glsl"

#define CAMERA_SET 1
#include "camera.glsl"

layout(set = 3, binding = 0) uniform sampler2D uBeam;

layout(location = 0) out vec4 oColor;

layout(push_constant) uniform uuPushConstant {
  uint uWidth, uHeight, uMaxLevel, uViewType, uBeamEnable, uBeamSize;
  float uProjFactor;
};

vec3 Heat(in float x) { return sin(clamp(x, 0.0, 1.0) * 3.0 - vec3(1, 2, 3)) * 0.5 + 0.5; }


void main()
{
  vec2 coord = gl_FragCoord.xy / vec2(uWidth, uHeight);
  //coord.y = 1.0 - coord.y;  // Flip Y - for OpenGL
  vec3 o = uPosition.xyz, d = Camera_GenRay(coord);

    // Map ray direction to color for testing (normalized from -1..1 to 0..1)
  //vec3 color = d * 0.5 + 0.5;

  //oColor = vec4(color, 1.0);

  //return;
  vec3 oPos, oNormal;
  uint oIter;
  uint oVoxColor = 0u;
  bool oHit = false;

  if (uBeamEnable == 1)
  {
    float beam = textureLod(uBeam, coord, 0).r * 0.98;
    if (!isinf(beam))
    {
      oHit = DAG_RayMarch(uMaxLevel, uProjFactor,
                          beam, o + beam * d,
                          d, oPos, oNormal, oIter, oVoxColor);
    }

  }
  else
  {
    oHit = DAG_RayMarch(uMaxLevel, uProjFactor,
                        0.0, o, d, oPos, oNormal, oIter, oVoxColor);
  }
/*
  oHit = DAG_RayMarch(uMaxLevel,uProjFactor, 
                      0.0, o, d, oPos, oNormal, oIter);
*/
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
    color = vec3(float((oVoxColor >> 16) & 0xFFu),
                 float((oVoxColor >>  8) & 0xFFu),
                 float( oVoxColor        & 0xFFu)) / 255.0;
  }
  else 
  {
    // Normal visualization
    color = oNormal * 0.5 + 0.5;
  }
  oColor = vec4(color, 1.0);
}
