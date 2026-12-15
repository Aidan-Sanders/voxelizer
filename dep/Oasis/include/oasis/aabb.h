#pragma once
#ifndef AABB_H
#define AABB_H 
#include <array>

struct aabb_t 
{
  std::array<float, 3> min;
  std::array<float, 3> max;
};

#endif 