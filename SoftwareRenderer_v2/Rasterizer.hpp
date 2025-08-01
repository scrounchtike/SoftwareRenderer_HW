

#ifndef Rasterizer_hpp
#define Rasterizer_hpp

#include <stdio.h>

#include "include/fpm/fixed.hpp"
#include "include/fpm/math.hpp"
#include "include/fpm/ios.hpp"

#include "Canvas.hpp"
#include "math.hpp"

void Rasterize(Canvas& canvas, Vec2i* pts, Vec3_x16* normals, int width, int height);
void Rasterizef(Canvas& canvas, Vec2i* pts, float* pts_z, Vec3* normals, int width, int height);

#endif /* Rasterizer_hpp */
