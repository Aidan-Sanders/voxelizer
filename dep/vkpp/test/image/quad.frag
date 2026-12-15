//
// Copyright (c) 2024 REFUGE STUDIOS PTY LTD. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification,
// are not permitted without the express permission of Refuge Studios Pty Ltd.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by Refuge Studios Pty Ltd.
// Unauthorized use, reproduction, or distribution of this Software, or any portion
// of it, may result in severe civil and criminal penalties and will be prosecuted
// to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
// PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
// OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
// OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//

#version 450

layout(set = 0, binding = 0) uniform sampler2DArray uSampler;

layout(location = 0) out vec4 oColor;

layout(push_constant) uniform PushConstants {
  uint uWidth, uHeight, uLayer;
};

void main()
{
    // Convert gl_FragCoord.xy to [0,1] UVs
    vec2 uv = gl_FragCoord.xy / vec2(uWidth, uHeight);

    // Sample from the texture array at layer uLayer
    oColor = texture(uSampler, vec3(uv, float(uLayer)));
}