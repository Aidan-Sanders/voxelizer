#pragma once
#ifndef TEST_TRI_BOX_HPP
#define TEST_TRI_BOX_HPP

// #define SSE
#define AVX


#ifdef AVX // AVX-512 version
#include <immintrin.h>

struct tri8_soa_t
{
  __m256 v0x, v0y, v0z;
  __m256 v1x, v1y, v1z;
  __m256 v2x, v2y, v2z;
};

inline __m256 abs_ps(__m256 v) 
{
  const __m256 mask = _mm256_castsi256_ps(_mm256_set1_epi32(0x7FFFFFFF));
  return _mm256_and_ps(v, mask);
}

inline __m256 cross3_ps(__m256 a, __m256 b) 
{
  const __m256 a_yzx = _mm256_permute_ps(a, _MM_SHUFFLE(3, 0, 2, 1));
  const __m256 a_zxy = _mm256_permute_ps(a, _MM_SHUFFLE(3, 1, 0, 2));
  const __m256 b_yzx = _mm256_permute_ps(b, _MM_SHUFFLE(3, 0, 2, 1));
  const __m256 b_zxy = _mm256_permute_ps(b, _MM_SHUFFLE(3, 1, 0, 2));
  return _mm256_sub_ps(_mm256_mul_ps(a_yzx, b_zxy), _mm256_mul_ps(a_zxy, b_yzx));
}

int test_tri_box_avx_batch8(const std::array<float, 3>& box_center, float box_half_side, const tri8_soa_t& tri8) 
{
  const __m256 half = _mm256_set1_ps(box_half_side);
  const __m256 neg_half = _mm256_sub_ps(_mm256_setzero_ps(), half);
  const __m256 cx = _mm256_set1_ps(box_center[0]);
  const __m256 cy = _mm256_set1_ps(box_center[1]);
  const __m256 cz = _mm256_set1_ps(box_center[2]);

  // Translate triangle to box space
  __m256 v0x = _mm256_sub_ps(tri8.v0x, cx);
  __m256 v0y = _mm256_sub_ps(tri8.v0y, cy);
  __m256 v0z = _mm256_sub_ps(tri8.v0z, cz);
  __m256 v1x = _mm256_sub_ps(tri8.v1x, cx);
  __m256 v1y = _mm256_sub_ps(tri8.v1y, cy);
  __m256 v1z = _mm256_sub_ps(tri8.v1z, cz);
  __m256 v2x = _mm256_sub_ps(tri8.v2x, cx);
  __m256 v2y = _mm256_sub_ps(tri8.v2y, cy);
  __m256 v2z = _mm256_sub_ps(tri8.v2z, cz);

  // AABB test
  __m256 minx = _mm256_min_ps(_mm256_min_ps(v0x, v1x), v2x);
  __m256 miny = _mm256_min_ps(_mm256_min_ps(v0y, v1y), v2y);
  __m256 minz = _mm256_min_ps(_mm256_min_ps(v0z, v1z), v2z);
  __m256 maxx = _mm256_max_ps(_mm256_max_ps(v0x, v1x), v2x);
  __m256 maxy = _mm256_max_ps(_mm256_max_ps(v0y, v1y), v2y);
  __m256 maxz = _mm256_max_ps(_mm256_max_ps(v0z, v1z), v2z);

  __m256 aabb = _mm256_and_ps(
    _mm256_and_ps(_mm256_cmp_ps(minx, half, _CMP_LE_OS), _mm256_cmp_ps(maxx, neg_half, _CMP_GE_OS)),
    _mm256_and_ps(_mm256_cmp_ps(miny, half, _CMP_LE_OS), _mm256_cmp_ps(maxy, neg_half, _CMP_GE_OS))
  );
  aabb = _mm256_and_ps(aabb,
    _mm256_and_ps(_mm256_cmp_ps(minz, half, _CMP_LE_OS), _mm256_cmp_ps(maxz, neg_half, _CMP_GE_OS)));

  int aabb_mask = _mm256_movemask_ps(aabb);
  if (aabb_mask == 0) return 0;

  // Edges
  __m256 e0x = _mm256_sub_ps(v1x, v0x);
  __m256 e0y = _mm256_sub_ps(v1y, v0y);
  __m256 e0z = _mm256_sub_ps(v1z, v0z);
  __m256 e1x = _mm256_sub_ps(v2x, v1x);
  __m256 e1y = _mm256_sub_ps(v2y, v1y);
  __m256 e1z = _mm256_sub_ps(v2z, v1z);
  __m256 e2x = _mm256_sub_ps(v0x, v2x);
  __m256 e2y = _mm256_sub_ps(v0y, v2y);
  __m256 e2z = _mm256_sub_ps(v0z, v2z);

  // Normal test
  __m256 nx = _mm256_sub_ps(_mm256_mul_ps(e0y, e1z), _mm256_mul_ps(e0z, e1y));
  __m256 ny = _mm256_sub_ps(_mm256_mul_ps(e0z, e1x), _mm256_mul_ps(e0x, e1z));
  __m256 nz = _mm256_sub_ps(_mm256_mul_ps(e0x, e1y), _mm256_mul_ps(e0y, e1x));

  __m256 r = _mm256_mul_ps(half, _mm256_add_ps(_mm256_add_ps(abs_ps(nx), abs_ps(ny)), abs_ps(nz)));
  __m256 d = _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(nx, v0x), _mm256_mul_ps(ny, v0y)), _mm256_mul_ps(nz, v0z));
  __m256 plane = _mm256_cmp_ps(abs_ps(d), r, _CMP_LE_OS);
  int plane_mask = _mm256_movemask_ps(plane);

  int result_mask = aabb_mask & plane_mask;
  if (result_mask == 0) return 0;

  // SAT test for edge-box cross products
  auto axis_test = [&](const __m256& ex, const __m256& ey, const __m256& ez) -> __m256 {
    const __m256 abs_ex = abs_ps(ex);
    const __m256 abs_ey = abs_ps(ey);
    const __m256 abs_ez = abs_ps(ez);

    // Axis X
    __m256 r_x   = _mm256_mul_ps(half, _mm256_add_ps(abs_ey, abs_ez));
    __m256 p0x   = _mm256_sub_ps(_mm256_mul_ps(ez, v0y), _mm256_mul_ps(ey, v0z));
    __m256 p1x   = _mm256_sub_ps(_mm256_mul_ps(ez, v1y), _mm256_mul_ps(ey, v1z));
    __m256 p2x   = _mm256_sub_ps(_mm256_mul_ps(ez, v2y), _mm256_mul_ps(ey, v2z));
    __m256 minx  = _mm256_min_ps(_mm256_min_ps(p0x, p1x), p2x);
    __m256 maxx  = _mm256_max_ps(_mm256_max_ps(p0x, p1x), p2x);
    __m256 failx = _mm256_or_ps(_mm256_cmp_ps(minx, r_x, _CMP_GT_OS),
                                _mm256_cmp_ps(maxx, _mm256_sub_ps(_mm256_setzero_ps(), r_x), _CMP_LT_OS));

    // Axis Y
    __m256 r_y   = _mm256_mul_ps(half, _mm256_add_ps(abs_ex, abs_ez));
    __m256 p0y   = _mm256_sub_ps(_mm256_mul_ps(ex, v0z), _mm256_mul_ps(ez, v0x));
    __m256 p1y   = _mm256_sub_ps(_mm256_mul_ps(ex, v1z), _mm256_mul_ps(ez, v1x));
    __m256 p2y   = _mm256_sub_ps(_mm256_mul_ps(ex, v2z), _mm256_mul_ps(ez, v2x));
    __m256 miny  = _mm256_min_ps(_mm256_min_ps(p0y, p1y), p2y);
    __m256 maxy  = _mm256_max_ps(_mm256_max_ps(p0y, p1y), p2y);
    __m256 faily = _mm256_or_ps(_mm256_cmp_ps(miny, r_y, _CMP_GT_OS),
                                _mm256_cmp_ps(maxy, _mm256_sub_ps(_mm256_setzero_ps(), r_y), _CMP_LT_OS));

    // Axis Z
    __m256 r_z   = _mm256_mul_ps(half, _mm256_add_ps(abs_ex, abs_ey));
    __m256 p0z   = _mm256_sub_ps(_mm256_mul_ps(ey, v0x), _mm256_mul_ps(ex, v0y));
    __m256 p1z   = _mm256_sub_ps(_mm256_mul_ps(ey, v1x), _mm256_mul_ps(ex, v1y));
    __m256 p2z   = _mm256_sub_ps(_mm256_mul_ps(ey, v2x), _mm256_mul_ps(ex, v2y));
    __m256 minz  = _mm256_min_ps(_mm256_min_ps(p0z, p1z), p2z);
    __m256 maxz  = _mm256_max_ps(_mm256_max_ps(p0z, p1z), p2z);
    __m256 failz = _mm256_or_ps(_mm256_cmp_ps(minz, r_z, _CMP_GT_OS),
                                _mm256_cmp_ps(maxz, _mm256_sub_ps(_mm256_setzero_ps(), r_z), _CMP_LT_OS));

    return _mm256_or_ps(_mm256_or_ps(failx, faily), failz);
  };

  __m256 fail = _mm256_or_ps(_mm256_or_ps(axis_test(e0x, e0y, e0z),
                                          axis_test(e1x, e1y, e1z)),
                                          axis_test(e2x, e2y, e2z));
  int fail_mask = _mm256_movemask_ps(fail);

  return result_mask & (~fail_mask & 0xFF);
}

#endif // AVX

/*
 * Copyright 2020 Tomas Akenine-Möller
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
 * to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all copies or substantial
 * portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS
 * OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT
 * OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

/*
 * AABB-triangle overlap test code
 * by Tomas Akenine-Möller
 * Function: int tri_box_overlap(float boxcenter[3],
 *           float boxhalfsize[3],float triverts[3][3]);
 * History:
 *   2001-03-05: released the code in its first version
 *   2001-06-18: changed the order of the tests, faster
 * 
 * Acknowledgement: Many thanks to Pierre Terdiman for
 * suggestions and discussions on how to optimize code.
 * Thanks to David Hunt for finding a ">="-bug!
 */

#include <math.h>
#include <stdio.h>

#define X 0
#define Y 1
#define Z 2

#define CROSS(dest,v1,v2) \
  dest[0]=v1[1]*v2[2]-v1[2]*v2[1]; \
  dest[1]=v1[2]*v2[0]-v1[0]*v2[2]; \
  dest[2]=v1[0]*v2[1]-v1[1]*v2[0];

#define DOT(v1,v2) (v1[0]*v2[0]+v1[1]*v2[1]+v1[2]*v2[2])

#define SUB(dest,v1,v2) \
  dest[0]=v1[0]-v2[0]; \
  dest[1]=v1[1]-v2[1]; \
  dest[2]=v1[2]-v2[2];

#define FINDMINMAX(x0,x1,x2,min,max) \
  min = max = x0;   \
  if(x1<min) min=x1;\
  if(x1>max) max=x1;\
  if(x2<min) min=x2;\
  if(x2>max) max=x2;

int plane_box_overlap(float normal[3], float vert[3], float maxbox[3]) // -NJMP-
{
  int q;
  float vmin[3],vmax[3],v;
  for(q=X;q<=Z;q++)
  {
    v=vert[q];					// -NJMP-
    if(normal[q]>0.0f)
    {
      vmin[q]=-maxbox[q] - v;	// -NJMP-
      vmax[q]= maxbox[q] - v;	// -NJMP-
    }
    else
    {
      vmin[q]= maxbox[q] - v;	// -NJMP-
      vmax[q]=-maxbox[q] - v;	// -NJMP-
    }
  }
  if(DOT(normal,vmin)>0.0f) return 0;	// -NJMP-
  if(DOT(normal,vmax)>=0.0f) return 1;	// -NJMP-
  return 0;
}

/*======================== X-tests ========================*/

#define AXISTEST_X01(a, b, fa, fb)                          \
  p0 = a*v0[Y] - b*v0[Z];                                   \
  p2 = a*v2[Y] - b*v2[Z];                                   \
  if(p0<p2) {min=p0; max=p2;} else {min=p2; max=p0;}        \
  rad = fa * boxhalfsize[Y] + fb * boxhalfsize[Z];          \
  if(min>rad || max<-rad) return 0;

#define AXISTEST_X2(a, b, fa, fb)                           \
  p0 = a*v0[Y] - b*v0[Z];                                   \
  p1 = a*v1[Y] - b*v1[Z];                                   \
  if(p0<p1) {min=p0; max=p1;} else {min=p1; max=p0;}        \
  rad = fa * boxhalfsize[Y] + fb * boxhalfsize[Z];          \
  if(min>rad || max<-rad) return 0;

/*======================== Y-tests ========================*/

#define AXISTEST_Y02(a, b, fa, fb)                          \
  p0 = -a*v0[X] + b*v0[Z];                                  \
  p2 = -a*v2[X] + b*v2[Z];                                  \
  if(p0<p2) {min=p0; max=p2;} else {min=p2; max=p0;}        \
  rad = fa * boxhalfsize[X] + fb * boxhalfsize[Z];          \
  if(min>rad || max<-rad) return 0;

#define AXISTEST_Y1(a, b, fa, fb)                           \
  p0 = -a*v0[X] + b*v0[Z];                                  \
  p1 = -a*v1[X] + b*v1[Z];                                  \
  if(p0<p1) {min=p0; max=p1;} else {min=p1; max=p0;}        \
  rad = fa * boxhalfsize[X] + fb * boxhalfsize[Z];          \
  if(min>rad || max<-rad) return 0;

/*======================== Z-tests ========================*/

#define AXISTEST_Z12(a, b, fa, fb)                          \
  p1 = a*v1[X] - b*v1[Y];                                   \
  p2 = a*v2[X] - b*v2[Y];                                   \
  if(p2<p1) {min=p2; max=p1;} else {min=p1; max=p2;}        \
  rad = fa * boxhalfsize[X] + fb * boxhalfsize[Y];          \
  if(min>rad || max<-rad) return 0;

#define AXISTEST_Z0(a, b, fa, fb)                           \
  p0 = a*v0[X] - b*v0[Y];                                   \
  p1 = a*v1[X] - b*v1[Y];                                   \
  if(p0<p1) {min=p0; max=p1;} else {min=p1; max=p0;}        \
  rad = fa * boxhalfsize[X] + fb * boxhalfsize[Y];          \
  if(min>rad || max<-rad) return 0;

int tri_box_overlap(float boxcenter[3],float boxhalfsize[3],float triverts[3][3])
{
  // use separating axis theorem to test overlap between triangle and box
  // need to test for overlap in these directions:
  //  
  //  1) the {x,y,z}-directions (actually, since we use the AABB of the triangle 
  //     we do not even need to test these)
  //
  //  2) normal of the triangle 
  //
  //  3) crossproduct(edge from tri, {x,y,z}-directin) this gives 3x3=9 more tests
  
  float v0[3],v1[3],v2[3];
  float min,max,p0,p1,p2,rad,fex,fey,fez; // -NJMP- "d" local variable removed
  float normal[3],e0[3],e1[3],e2[3];

  // This is the fastest branch on Sun 
  // move everything so that the boxcenter is in (0,0,0)

  SUB(v0,triverts[0],boxcenter);
  SUB(v1,triverts[1],boxcenter);
  SUB(v2,triverts[2],boxcenter);

  // compute triangle edges
  SUB(e0,v1,v0); // tri edge 0
  SUB(e1,v2,v1); // tri edge 1
  SUB(e2,v0,v2); // tri edge 2

  // Bullet 3:
  //   test the 9 tests first (this was faster)
  fex = fabsf(e0[X]);
  fey = fabsf(e0[Y]);
  fez = fabsf(e0[Z]);

  AXISTEST_X01(e0[Z], e0[Y], fez, fey);
  AXISTEST_Y02(e0[Z], e0[X], fez, fex);
  AXISTEST_Z12(e0[Y], e0[X], fey, fex);

  fex = fabsf(e1[X]);
  fey = fabsf(e1[Y]);
  fez = fabsf(e1[Z]);

  AXISTEST_X01(e1[Z], e1[Y], fez, fey);
  AXISTEST_Y02(e1[Z], e1[X], fez, fex);
  AXISTEST_Z0(e1[Y], e1[X], fey, fex);

  fex = fabsf(e2[X]);
  fey = fabsf(e2[Y]);
  fez = fabsf(e2[Z]);

  AXISTEST_X2(e2[Z], e2[Y], fez, fey);
  AXISTEST_Y1(e2[Z], e2[X], fez, fex);
  AXISTEST_Z12(e2[Y], e2[X], fey, fex);

  // Bullet 1:
  //   first test overlap in the {x,y,z}-directions
  //   find min, max of the triangle each direction, and test for overlap in
  //   that direction -- this is equivalent to testing a minimal AABB around
  //   the triangle against the AABB

  // test in X-direction
  FINDMINMAX(v0[X],v1[X],v2[X],min,max);
  if(min>boxhalfsize[X] || max<-boxhalfsize[X]) return 0;

  // test in Y-direction
  FINDMINMAX(v0[Y],v1[Y],v2[Y],min,max);
  if(min>boxhalfsize[Y] || max<-boxhalfsize[Y]) return 0;

  // test in Z-direction
  FINDMINMAX(v0[Z],v1[Z],v2[Z],min,max);
  if(min>boxhalfsize[Z] || max<-boxhalfsize[Z]) return 0;

  // Bullet 2:
  //  test if the box intersects the plane of the triangle
  //  compute plane equation of triangle: normal*x+d=0
  CROSS(normal,e0,e1);

  // -NJMP- (line removed here)
  if(!plane_box_overlap(normal,v0,boxhalfsize)) return 0;	// -NJMP-

  return 1; // box and triangle overlaps
}

void barycentric(const float p[3], const float triverts[3][3],
                 float& u, float& v, float& w)
{
  float v0[3] = {
    triverts[1][0] - triverts[0][0],
    triverts[1][1] - triverts[0][1],
    triverts[1][2] - triverts[0][2]
  };

  float v1[3] = {
    triverts[2][0] - triverts[0][0],
    triverts[2][1] - triverts[0][1],
    triverts[2][2] - triverts[0][2]
  };

  float v2[3] = {
    p[0] - triverts[0][0],
    p[1] - triverts[0][1],
    p[2] - triverts[0][2]
  };

  float d00 = DOT(v0, v0);
  float d01 = DOT(v0, v1);
  float d11 = DOT(v1, v1);
  float d20 = DOT(v2, v0);
  float d21 = DOT(v2, v1);

  float denom = d00 * d11 - d01 * d01;

  v = (d11 * d20 - d01 * d21) / denom;
  w = (d00 * d21 - d01 * d20) / denom;
  u = 1.0f - v - w;
}

#undef X 
#undef Y
#undef Z 

#endif // TEST_TRI_BOX_HPP