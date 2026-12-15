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

layout(push_constant) uniform uuPushConstant {
  uint uWidth, uHeight, uMaxLevel, uBeamSize;
	float uProjFactor;
};

layout(location = 0) out float oFragT;

void main() 
{
  vec2 coord = gl_FragCoord.xy / vec2(uWidth, uHeight) * uBeamSize;
	vec3 o = vec3(uPosition.x, uPosition.y, uPosition.z), d = Camera_GenRay(coord);

 	float oT, oVoxScale;
  bool oHit = DAG_RayMarchCoarse(uMaxLevel, uProjFactor, o, d, oT, oVoxScale);
	oT = oHit ? max(oT - oVoxScale, 0.0) : uintBitsToFloat(0x7F800000u /* inf */);

	oFragT = oT;
}
