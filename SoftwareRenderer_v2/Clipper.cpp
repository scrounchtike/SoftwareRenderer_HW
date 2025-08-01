//
//  Clipper.cpp
//  SoftwareRenderer_v2
//
//  Created by Marc-Étienne Beaulieu on 2023-07-12.
//  Copyright © 2023 scrounchtike. All rights reserved.
//

#include "Clipper.hpp"

Vec4 vec4_lerp(Vec4 a, Vec4 b, float t)
{
	return a*(1-t) + b*t;
}

Vec3fxp16 vec3fxp16_lerp(Vec3fxp16 a, Vec3fxp16 b, float t)
{
	return a*fxp16{(1-t)} + b*fxp16{t};
}

Vec3_x16 vec3_x16_lerp(Vec3_x16 a, Vec3_x16 b, float t)
{
	Vec3fxp16 ax;
	memcpy(&ax, &a, sizeof(int16_t)*3);
	Vec3fxp16 bx;
	memcpy(&bx, &b, sizeof(int16_t)*3);
	Vec3fxp16 fxres = vec3fxp16_lerp(ax, bx, t);
	
	Vec3_x16 res;
	res.x = fxres.x.raw_value();
	res.y = fxres.y.raw_value();
	res.z = fxres.z.raw_value();
	return res;
}

Vec3 vec3_lerp(Vec3 a, Vec3 b, float t)
{
	return a*(1-t) + b*t;
}

Vec2 vec2_lerp(Vec2 a, Vec2 b, float t)
{
	return a*(1-t) + b*t;
}

Vertex vertex_lerp(Vertex a, Vertex b, float t)
{
	Vec4 npos = vec4_lerp(a.position, b.position, t);
	Vec2 nuv = vec2_lerp(a.uv, b.uv, t);
	Vec3_x16 nnormal = vec3_x16_lerp(a.normal, b.normal, t);
	// Vec3fxp16 nnormal = vec3fxp16_lerp(a.normal, b.normal, t);
	// Vec3 nnormal = vec3_lerp(a.normal, b.normal, t);
	return Vertex{npos, nuv, nnormal};
}

bool ClipTriangleAxis(const std::vector<Vertex>& vertices, int component_idx, std::vector<Vertex>& result)
{
	if (vertices.empty()) return false;
	std::vector<Vertex> copy_vertices = vertices;
	std::vector<Vertex> local_result;
	ClipTriangleComponent(copy_vertices, component_idx, 1.0f, local_result);
	copy_vertices.clear();
	
	if (local_result.empty())
	{
		return false;
	}
	
	ClipTriangleComponent(local_result, component_idx, -1.0f, copy_vertices);
	local_result.clear();
	
	if (copy_vertices.empty())
	{
		return false;
	}
	
	result = copy_vertices;
	return true;
}

void ClipTriangleComponent(const std::vector<Vertex>& vertices, int component_idx, float factor, std::vector<Vertex>& result)
{
	Vertex prev = vertices[vertices.size() - 1];
	float previous_component = prev.position[component_idx] * factor;
	bool previous_inside = previous_component <= prev.position.w;
	
	for (int i = 0; i < vertices.size(); ++i)
	{
		Vertex current = vertices[i];
		float current_component = current.position[component_idx] * factor;
		bool current_inside = current_component <= current.position.w;
		
		if (current_inside ^ previous_inside)
		{
			float lerp_t = (prev.position.w - previous_component) /
						   ((prev.position.w - previous_component) - (current.position.w - current_component));
			Vertex new_vertex = vertex_lerp(prev, current, lerp_t);
			result.push_back(new_vertex);
		}
		if (current_inside)
		{
			result.push_back(current);
		}
		
		prev = current;
		previous_component = current_component;
		previous_inside = current_inside;
	}
}
