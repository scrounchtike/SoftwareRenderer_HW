
#ifndef Clipper_hpp
#define Clipper_hpp

#include <stdio.h>
#include <vector>

#include "math.hpp"

struct Vertex
{
	Vec4 position;
	Vec2 uv;
	Vec3_x16 normal;
	// Vec3fxp16 normal;
	// Vec3 normal;
};

bool ClipTriangleAxis(const std::vector<Vertex>& vertices, int component_idx, std::vector<Vertex>& result);
void ClipTriangleComponent(const std::vector<Vertex>& vertices, int component_idx, float factor, std::vector<Vertex>& result);

#endif /* Clipper_hpp */
