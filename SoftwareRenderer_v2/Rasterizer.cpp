//
//  Rasterizer.cpp
//  SoftwareRenderer_v2
//
//  Created by Marc-Étienne Beaulieu on 2023-07-07.
//  Copyright © 2023 scrounchtike. All rights reserved.
//

#include "Rasterizer.hpp"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <stdint.h>
#include <cassert>
#include <cstdint>

float to_float(int a)
{
	int sign = 0;
	if (a < 0)
		sign = 1;
	
	/*
	int lzc = 0;
	uint32_t mask = 0x80000000;
	while (!(mask & a))
	{
		lzc++;
		mask >>= 1;
		if (mask == 0)
			break;
	}
	*/
	int lzc = 0;
	// uint32_t mask = 0x80000000;
	for (int i = 31; i >= 0; --i)
	{
		if (a & (1 << i))
		{
			lzc = i;
			break;
		}
	}
	lzc = 31 - lzc;
	uint32_t exp = static_cast<uint32_t>((31-lzc) + 127);
	
	int32_t shftamt = lzc + 23 + 1;
	if (shftamt < 0) assert(false);
	uint32_t mantissa = (a << shftamt) & 0x007FFFFF;
	
	uint32_t flt = (sign << 31) | ((exp & 0xFF) << 23) | (mantissa & 0x007FFFFF);
	float f = *(float*)((void*)&flt);
	return f;
}

Vec3_x16 vec3_to_fxp32(Vec3 v)
{
	uint32_t xraw = *(uint32_t*)((void*)&v.x);
	uint32_t yraw = *(uint32_t*)((void*)&v.y);
	uint32_t zraw = *(uint32_t*)((void*)&v.z);
	
	int xsign = xraw & 0x80000000;
	int ysign = yraw & 0x80000000;
	int zsign = zraw & 0x80000000;
	uint32_t xmantissa = xraw & 0x7FFFFF;
	uint32_t ymantissa = yraw & 0x7FFFFF;
	uint32_t zmantissa = zraw & 0x7FFFFF;
	int32_t xexp = ((xraw & 0x7F800000) >> 23) - 127;
	int32_t yexp = ((yraw & 0x7F800000) >> 23) - 127;
	int32_t zexp = ((zraw & 0x7F800000) >> 23) - 127;
	/*if (xexp > 0 || yexp > 0 || zexp > 0)
	{
		int32_t x = 0x11111100;
		int32_t y = 0x00000100;
		int32_t z = 0x00000100;
		return Vec3i(x,y,z);
	}*/
	//if (xexp > 0) assert(false);
	//if (yexp > 0) assert(false);
	xexp = -xexp;
	yexp = -yexp;
	zexp = -zexp;
	
	xmantissa |= 0x00800000;
	ymantissa |= 0x00800000;
	zmantissa |= 0x00800000;
	if (xexp > 0) xmantissa >>= xexp; else xmantissa <<= xexp;
	if (yexp > 0) ymantissa >>= yexp; else ymantissa <<= yexp;
	if (zexp > 0) zmantissa >>= zexp; else zmantissa <<= zexp;
	
	int64_t x = xmantissa >> 9;
	int64_t y = ymantissa >> 9;
	int64_t z = zmantissa >> 9;
	if (xsign) x = -x;
	if (ysign) x = -y;
	if (zsign) x = -z;
	
	return Vec3_x16((int16_t)x, (int16_t)y, (int16_t)z);
}

void shade_fragmentf(Canvas& canvas, Vec2i frag_pos, Vec3 normal)
{
	static Vec3 light = Vec3(-0.3f, 0.9f, 0.4f).normalize();
	
	float luminosity = dot(light, normal);
	// if (luminosity < 0.10f)
	//	luminosity = 0.10f;
	
	Vec3 frag_color = Vec3(255,255,255)*luminosity;
	frag_color.x = std::max(0.0f, frag_color.x);
	frag_color.y = std::max(0.0f, frag_color.y);
	frag_color.z = std::max(0.0f, frag_color.z);
	canvas.draw(frag_pos.x, frag_pos.y, Vec3i(frag_color.x, frag_color.y, frag_color.z));
}

void shade_fragment_old(Canvas& canvas, Vec2i frag_pos, Vec3fxp16 normalx)
{
	static Vec3 light = Vec3(-0.1f, 0.9f, -0.4f);
	
	Vec3 normal = Vec3(static_cast<float>(normalx.x), static_cast<float>(normalx.y), static_cast<float>(normalx.z));
	
	float luminosity = dot(light, normal);
	
	Vec3 frag_color = Vec3(255,255,255)*luminosity;
	frag_color.x = std::max(0.0f, frag_color.x);
	frag_color.y = std::max(0.0f, frag_color.y);
	frag_color.z = std::max(0.0f, frag_color.z);
	canvas.draw(frag_pos.x, frag_pos.y, Vec3i(frag_color.x, frag_color.y, frag_color.z));
}

int16_t float_to_fxp16(float a)
{
	return static_cast<int16_t>(a * (1 << 14));
}

void shade_fragment(Canvas& canvas, Vec2i frag_pos, Vec3_x16 normal)
{
	int16_t lx = float_to_fxp16(-0.3f);
	int16_t ly = float_to_fxp16(0.9f);
	int16_t lz = float_to_fxp16(0.4f);
	// Vec3fxp16 light = Vec3fxp16(fxp16{-0.3f}, fxp16{0.9f}, fxp16{0.4f});
	// fxp16 light_length = sqrt(light.x*light.x + light.y*light.y + light.z*light.z);
	// light = Vec3fxp16(light.x/light_length, light.y/light_length, light.z/light_length);
	
	//int16_t rawlightx = light.x.raw_value();
	//int16_t rawlighty = light.y.raw_value();
	//int16_t rawlightz = light.z.raw_value();
	// int16_t rawnormalx = normal.x.raw_value();
	// int16_t rawnormaly = normal.y.raw_value();
	// int16_t rawnormalz = normal.z.raw_value();
	
	// using fxp16 = fpm::fixed<std::int16_t, std::int32_t, 14>; // Q1.1.14
	int32_t xmul = (int32_t)lx * (int32_t)normal.x;
	int32_t ymul = (int32_t)ly * (int32_t)normal.y;
	int32_t zmul = (int32_t)lz * (int32_t)normal.z;
	int32_t muladd = xmul + ymul + zmul;
	
	int16_t xres = (muladd >> 14);
	// int16_t yres = (ymul >> 14);
	// int16_t zres = (zmul >> 14);
	
	
	//fxp16 tluminosity = light.x*normal.x + light.y*normal.y + light.z*normal.z;
	//unsigned short trawlum = tluminosity.raw_value();
	
	fxp16 luminosity;
	luminosity = *(fxp16*)((void*)&xres);
	
	if (luminosity < fxp16{0})
		luminosity = fxp16{0};
	if (luminosity > fxp16{1})
		luminosity = fxp16{1};
	
	/*
	static Vec3 light = Vec3(-0.1f, 0.9f, -0.4f);
	Vec3 normalf = Vec3(static_cast<float>(normal.x), static_cast<float>(normal.y), static_cast<float>(normal.z));
	float luminosityf = dot(light, normalf);
	fxp16 luminosity = fxp16{luminosityf};
	*/
	
	// fxp16 r = fxp16{0.99999f} * luminosity;
	// fxp16 g = fxp16{0.99999f} * luminosity;
	// fxp16 b = fxp16{0.99999f} * luminosity; // 0.1.00000000000000  ->  0.0.11111111111111
	fxp16 r = luminosity;
	fxp16 g = luminosity;
	fxp16 b = luminosity;
	
	// int r32 = static_cast<float>(r) * 255.0f;
	// int g32 = static_cast<float>(g) * 255.0f;
	// int b32 = static_cast<float>(b) * 255.0f;
	
	// Q1.1.14 fixed format
	uint32_t rx = *(uint32_t*)((void*)&r);
	uint32_t gx = *(uint32_t*)((void*)&g);
	uint32_t bx = *(uint32_t*)((void*)&b);
	// rx += (pow(2,14)-1); gx += (pow(2,14)-1); bx += (pow(2,14)-1);
	uint32_t r8 = (rx >> 6) & 0xFF;
	uint32_t g8 = (gx >> 6) & 0xFF;
	uint32_t b8 = (bx >> 6) & 0xFF;
	
	Vec3i frag_color = Vec3i(r8, g8, b8);
	
	// frag_color.x = std::max(0.0f, frag_color.x);
	// frag_color.y = std::max(0.0f, frag_color.y);
	// frag_color.z = std::max(0.0f, frag_color.z);
	canvas.draw(frag_pos.x, frag_pos.y, frag_color);
}

Vec3 barycentricf(Vec2i* pts, Vec2i p)
{
	Vec3i u = Vec3i(pts[2].x-pts[0].x, pts[1].x-pts[0].x, pts[0].x-p.x);
	Vec3i v = Vec3i(pts[2].y-pts[0].y, pts[1].y-pts[0].y, pts[0].y-p.y);
	Vec3i uvi = cross(u, v);
	// Vec3 uv = Vec3((float)uvi.x, (float)uvi.y, (float)uvi.z);
	float fuvix = to_float(uvi.x);
	float fuviy = to_float(uvi.y);
	float fuviz = to_float(uvi.z);
	uint32_t fxraw = *(uint32_t*)((void*)&fuvix);
	Vec3 uv = Vec3(fuvix, fuviy, fuviz);
	
	
	
	if (std::abs(uv.z) < 1)
		return Vec3(-1,1,1);
	
	Vec3 res = Vec3(1.0f - (uv.x + uv.y) / uv.z, uv.x / uv.z, uv.y / uv.z);
	return res;
}

Vec3i barycentric2(Vec2i* pts, Vec2i p)
{
	Vec3i u = Vec3i(pts[2].x-pts[0].x, pts[1].x-pts[0].x, pts[0].x-p.x);
	Vec3i v = Vec3i(pts[2].y-pts[0].y, pts[1].y-pts[0].y, pts[0].y-p.y);
	Vec3i uv = cross(u, v);
	
	if (std::abs(uv.z) < 1)
		return Vec3i(-1,1,1);
	
	Vec3i res = Vec3i(uv.z - (uv.x + uv.y), uv.x, uv.y);
	if (uv.z < 0)
	{
		res.x *= -1;
		res.y *= -1;
		res.z *= -1;
	}
	return res;
}

Vec3i barycentric(Vec2i* pts, Vec2i p)
{
//	if (pts[0].x < 0 || pts[0].x > 480 || pts[0].y < 0 || pts[0].y > 640)
//		return Vec3fxp16(fxp16{-1},fxp16{1},fxp16{1});
//	if (pts[1].x < 0 || pts[1].x > 480 || pts[1].y < 0 || pts[1].y > 640)
//		return Vec3fxp16(fxp16{-1},fxp16{1},fxp16{1});
	
	Vec2i a = pts[0];
	Vec2i b = pts[1];
	Vec2i c = pts[2];
	
	Vec3i u = Vec3i(pts[2].x-pts[0].x, pts[1].x-pts[0].x, pts[0].x-p.x);
	Vec3i v = Vec3i(pts[2].y-pts[0].y, pts[1].y-pts[0].y, pts[0].y-p.y);
	// Vec3 uv = cross(Vec3(u.x, u.y, u.z), Vec3(v.x, v.y, v.z));
	Vec3i uv = cross(u, v);
	
	// Vec3 uvf = Vec3((float)uv.x, (float)uv.y, (float)uv.z);
	if (uv.z == 0)
	{
		// return Vec32(-1.0f, 0.0f, 0.0f);
		// return Vec3fxp32(fxp32{-1.0f},fxp32{1.0f},fxp32{1.0f});
		int32_t x = 0x11111100;
		int32_t y = 0x00000100;
		int32_t z = 0x00000100;
		return Vec3i(x,y,z);
		//fxp32 x2 = *(fxp32*)((void*)&x);
		//fxp32 y2 = *(fxp32*)((void*)&y);
		//fxp32 z2 = *(fxp32*)((void*)&z);
		//return Vec3fxp32(x2,y2,z2);
	}
	
	// Vec3 uvf = Vec3((float)uv.x, (float)uv.y, (float)uv.z);
	// Vec3 resf = Vec3(1.0f - (uvf.x + uvf.y) / uvf.z, uvf.x / uvf.z, uvf.y / uvf.z);
	
	Vec3 uvf = Vec3((float)uv.x, (float)uv.y, (float)uv.z);
	Vec3 resf = Vec3(1.0f - (uvf.x + uvf.y) / uvf.z, uvf.x / uvf.z, uvf.y / uvf.z);
	
	uint32_t xraw = *(uint32_t*)((void*)&resf.x);
	uint32_t yraw = *(uint32_t*)((void*)&resf.y);
	uint32_t zraw = *(uint32_t*)((void*)&resf.z);
	
	int xsign = xraw & 0x80000000;
	int ysign = yraw & 0x80000000;
	int zsign = zraw & 0x80000000;
	uint32_t xmantissa = xraw & 0x7FFFFF;
	uint32_t ymantissa = yraw & 0x7FFFFF;
	uint32_t zmantissa = zraw & 0x7FFFFF;
	int32_t xexp = ((xraw & 0x7F800000) >> 23) - 127;
	int32_t yexp = ((yraw & 0x7F800000) >> 23) - 127;
	int32_t zexp = ((zraw & 0x7F800000) >> 23) - 127;
	/*if (xexp > 0 || yexp > 0 || zexp > 0)
	{
		int32_t x = 0x11111100;
		int32_t y = 0x00000100;
		int32_t z = 0x00000100;
		return Vec3i(x,y,z);
	}*/
	//if (xexp > 0) assert(false);
	//if (yexp > 0) assert(false);
	xexp = -xexp;
	yexp = -yexp;
	zexp = -zexp;
	
	xmantissa |= 0x00800000;
	ymantissa |= 0x00800000;
	zmantissa |= 0x00800000;
	if (xexp > 0) xmantissa >>= xexp; else xmantissa <<= xexp;
	if (yexp > 0) ymantissa >>= yexp; else ymantissa <<= yexp;
	if (zexp > 0) zmantissa >>= zexp; else zmantissa <<= zexp;
	
	int64_t x = xmantissa >> 15;
	int64_t y = ymantissa >> 15;
	int64_t z = zmantissa >> 15;
	if (xsign) x = -x;
	if (ysign) x = -y;
	if (zsign) x = -z;
	
	
	
	
	
	//fxp32 uvx_res = fxp32{resf.x};
	//fxp32 uvy_res = fxp32{resf.y};
	//fxp32 uvz_res = fxp32{resf.z};
	
	//int64_t x = uvx_res.raw_value();
	//int64_t y = uvy_res.raw_value();
	//int64_t z = uvz_res.raw_value();
	
	// using fxp32 = fpm::fixed<std::int32_t, std::int64_t, 8>; // Q24.8
	/*
	int64_t uvz_fxp = uv.z << 8;
	int64_t uvx_fxp = uv.x << 8;
	int64_t uvy_fxp = uv.y << 8;
	int64_t uvx_uvy = uvx_fxp + uvy_fxp;
	//int32_t x = (int32_t)(((int64_t)(uvx_uvy) << 8) / (int64_t)uvz_fxp);
	//int32_t y = (int32_t)(((int64_t)(uvx_fxp) << 8) / (uvz_fxp));
	//int32_t z = (int32_t)(((int64_t)(uvy_fxp) << 8) / (uvz_fxp));
	int64_t uvx_uvy_shifted = uvx_uvy << 8;
	int64_t uvx_fxp_shifted = uvx_fxp << 8;
	int64_t uvy_fxp_shifted = uvy_fxp << 8;
	int64_t uvz_fxp_shifted = uvz_fxp << 8;
	int32_t x = (int32_t)(uvx_uvy_shifted / uvz_fxp);
	int32_t y = (int32_t)(uvx_fxp_shifted / uvz_fxp);
	int32_t z = (int32_t)(uvy_fxp_shifted / uvz_fxp);
	x = 0x00000100 - x;
	*/
	
	return Vec3i(x,y,z);
	
	// fxp32 uvz = fxp32{uv.z};
	// fxp32 x = fxp32{uv.x + uv.y} / uvz;
	//fxp32 y = fxp32{uv.x} / uvz;
	//fxp32 z = fxp32{uv.y} / uvz;
	
	/*
	float x = (float)(uv.x + uv.y) / (float)(uv.z);
	float y = (float)(uv.x) / (float)(uv.z);
	float z = (float)(uv.y) / (float)(uv.z);
	*/
	//fxp32 x2 = *(fxp32*)((void*)&x);
	//fxp32 y2 = *(fxp32*)((void*)&y);
	//fxp32 z2 = *(fxp32*)((void*)&z);
	//Vec3fxp32 res = Vec3fxp32(x2,y2,z2);
	//return res;
	//Vec3fxp16 res = Vec3fxp16(fxp16{resf.x}, fxp16{resf.y}, fxp16{resf.z});
	//Vec3 resf2 = Vec3(static_cast<float>(res.x), static_cast<float>(res.y), static_cast<float>(res.z));
	//return resf2;
	
	//Vec3 resf2 = Vec3(static_cast<float>(fxp32{resf.x}), static_cast<float>(fxp32{resf.y}), static_cast<float>(fxp32{resf.z}));
	//return resf2;
	
	// return Vec3fxp16(fxp16{resf.x}, fxp16{resf.y}, fxp16{resf.z});
	// return res;
	// return resf;
}

int16_t mul_fxp16(int16_t a, int16_t b)
{
	int32_t mul = (int32_t)a * (int32_t)b;
	int16_t res = (int16_t)(mul >> 14);
	return res;
}

Vec3_x16 mul_vec_fxp16(Vec3_x16 v, int16_t s)
{
	int16_t xres = mul_fxp16(v.x, s);
	int16_t yres = mul_fxp16(v.y, s);
	int16_t zres = mul_fxp16(v.z, s);
	return Vec3_x16(xres, yres, zres);
}

void Rasterize(Canvas& canvas, Vec2i* pts, Vec3_x16* normals, int width, int height)
{
	Vec2i bboxmin(width, height);
	// Vec2i bboxmin(height, width);
	Vec2i bboxmax(0, 0);
	Vec2i clamp(width, height);
	// Vec2i clamp(height, width);
	
	for (int i = 0; i < 3; i++)
	{
        bboxmin.x = std::max(0, std::min(bboxmin.x, pts[i].x));
		bboxmin.y = std::max(0, std::min(bboxmin.y, pts[i].y));

		bboxmax.x = std::min(clamp.x, std::max(bboxmax.x, pts[i].x));
		bboxmax.y = std::min(clamp.y, std::max(bboxmax.y, pts[i].y));
    }
	
	Vec2i p;
	for (p.x = bboxmin.x; p.x <= bboxmax.x; p.x++)
	{
        for (p.y = bboxmin.y; p.y <= bboxmax.y; p.y++)
		{
            // Vec3i bc_screen  = barycentric(pts, p);
			//Vec3i bc_screen = barycentric2(pts, p);
			//if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
			//	continue;
			//Vec3fxp16 bc_screen = barycentric(pts, p);
			//if (bc_screen.x < fxp16{0.0f} || bc_screen.y < fxp16{0.0f} || bc_screen.z < fxp16{0.0f})
			//	continue;
			Vec2i pts2[3] = { Vec2i(10,20),Vec2i(70,80),Vec2i(10,100) };
			Vec2i p2 = Vec2i(40,40);
			//Vec2i p2 = Vec2i(40,40);
			//Vec3i bc_screen = barycentric(pts, p);
			//if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
			//	continue;
			
			// Vec3_x16 bcx = bc_screen.x.raw_value();
			Vec3 bc_screen = barycentricf(pts2, p2);
			if (bc_screen.x < 0.0f || bc_screen.y < 0.0f || bc_screen.z < 0.0f)
				continue;
			
			// if (bc_screen.x > 1.0f) assert(false);
			// if (bc_screen.y > 1.0f) assert(false);
			// if (bc_screen.z > 1.0f) assert(false);
			
			// Vec3 normal = normals[0];
			// Vec3 normal0 = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
			// Vec3 normal1 = Vec3(static_cast<float>(normals[1].x), static_cast<float>(normals[1].y), static_cast<float>(normals[1].z));
			// Vec3 normal2 = Vec3(static_cast<float>(normals[2].x), static_cast<float>(normals[2].y), static_cast<float>(normals[2].z));
			//Vec3fxp16 normalx = normals[0]*bc_screen.x + normals[1]*bc_screen.y + normals[2]*bc_screen.z;
			
			// Vec3 normal0x = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
			// Vec3 normal1x = Vec3(static_cast<float>(normals[1].x), static_cast<float>(normals[1].y), static_cast<float>(normals[1].z));
			// Vec3 normal2x = Vec3(static_cast<float>(normals[2].x), static_cast<float>(normals[2].y), static_cast<float>(normals[2].z));
			// Vec3 normal = normal0x*bc_screen.x + normal1x*bc_screen.y + normal2x*bc_screen.z;
			// normal = normal.getNormalized();
			// Vec3fxp16 normalx = Vec3fxp16(fxp16{normal.z}, fxp16{normal.y}, fxp16{normal.z});
			
			/*
			Vec3_x16 normalx0 = mul_vec_fxp16(normals[0], bc_screen.x.raw_value());
			Vec3_x16 normalx1 = mul_vec_fxp16(normals[1], bc_screen.y.raw_value());
			Vec3_x16 normalx2 = mul_vec_fxp16(normals[2], bc_screen.z.raw_value());
			Vec3_x16 normalx = normalx0 + normalx1 + normalx2;
			*/
			// Vec3_x16 normalx = normals[0];
			
			
			//int16_t a = (bc_screen.x & 0xFF) << 6;
			//int16_t b = (bc_screen.y & 0xFF) << 6;
			//int16_t c = (bc_screen.z & 0xFF) << 6;
			Vec3_x16 abc = vec3_to_fxp32(bc_screen);
			int16_t a = abc.x;
			int16_t b = abc.y;
			int16_t c = abc.z;
			
			
			int16_t normal0x = (int16_t)(((int32_t)normals[0].x * (int32_t)a) >> 14);
			int16_t normal0y = (int16_t)(((int32_t)normals[0].y * (int32_t)a) >> 14);
			int16_t normal0z = (int16_t)(((int32_t)normals[0].z * (int32_t)a) >> 14);
			Vec3_x16 normal0 = Vec3_x16(normal0x, normal0y, normal0z);
			int16_t normal1x = (int16_t)(((int32_t)normals[1].x * (int32_t)b) >> 14);
			int16_t normal1y = (int16_t)(((int32_t)normals[1].y * (int32_t)b) >> 14);
			int16_t normal1z = (int16_t)(((int32_t)normals[1].z * (int32_t)b) >> 14);
			Vec3_x16 normal1 = Vec3_x16(normal1x, normal1y, normal1z);
			int16_t normal2x = (int16_t)(((int32_t)normals[2].x * (int32_t)c) >> 14);
			int16_t normal2y = (int16_t)(((int32_t)normals[2].y * (int32_t)c) >> 14);
			int16_t normal2z = (int16_t)(((int32_t)normals[2].z * (int32_t)c) >> 14);
			Vec3_x16 normal2 = Vec3_x16(normal2x, normal2y, normal2z);
			
			Vec3_x16 normalx = normal0 + normal1 + normal2;
			
			// Vec3_x16 normalx = normals[0];
			
			// Vec3_x16 normalx = normals[0]*a + normals[1]*fxp16{bc_screen.y} + normals[2]*fxp16{bc_screen.z};
			
			// Vec3 normal = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
			
			// if (normal.x > 1.01f) assert(false);
			// if (normal.y > 1.01f) assert(false);
			// if (normal.z > 1.01f) assert(false);
			// normal = normal.normalize();
			// shade_fragmentf(canvas, p, normal);
			shade_fragment(canvas, p, normalx);
        }
    }
}

void Rasterizef(Canvas& canvas, Vec2i* pts, float* pts_z, Vec3* normals, int width, int height)
{
	Vec2i bboxmin(width, height);
	Vec2i bboxmax(0, 0);
	Vec2i clamp(width, height);
	
	for (int i = 0; i < 3; i++)
	{
        bboxmin.x = std::max(0, std::min(bboxmin.x, pts[i].x));
		bboxmin.y = std::max(0, std::min(bboxmin.y, pts[i].y));

		bboxmax.x = std::min(clamp.x, std::max(bboxmax.x, pts[i].x));
		bboxmax.y = std::min(clamp.y, std::max(bboxmax.y, pts[i].y));
    }
	
	Vec2i p;
	for (p.x = bboxmin.x; p.x <= bboxmax.x; p.x++)
	{
        for (p.y = bboxmin.y; p.y <= bboxmax.y; p.y++)
		{
            // Vec3i bc_screen  = barycentric(pts, p);
			Vec3i bc_screen = barycentric2(pts, p);
			if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
				continue;
			// Vec3fxp16 bc_screen = barycentric(pts, p);
			// if (bc_screen.x < fxp16{0} || bc_screen.y < fxp16{0} || bc_screen.z < fxp16{0})
			//	continue;
			// Vec3 bc_screen = barycentricf(pts, p);
			// if (bc_screen.x < 0.0f || bc_screen.y < 0.0f || bc_screen.z < 0.0f)
			//	continue;
			
			
			// float pz = pts_z[0]*bc_screen.x + pts_z[1]*bc_screen.y + pts_z[2]*bc_screen.z;
			// pz = pz;
			// float cur_pixeldepth = canvas.depth_buffer[p.y][p.x];
			
			float fpz = pts_z[0]*bc_screen.x + pts_z[1]*bc_screen.y + pts_z[2]*bc_screen.z;
			unsigned short pz = (unsigned short)(fpz * std::numeric_limits<unsigned short>::max());
			pz = pz;
			unsigned short cur_pixeldepth = canvas.depth_buffer[p.y][p.x];
			if (pz < cur_pixeldepth)
			{
				// if (bc_screen.x > 1.0f) assert(false);
				// if (bc_screen.y > 1.0f) assert(false);
				// if (bc_screen.z > 1.0f) assert(false);
				
				// Vec3 normal = normals[0];
				// Vec3 normal0 = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
				// Vec3 normal1 = Vec3(static_cast<float>(normals[1].x), static_cast<float>(normals[1].y), static_cast<float>(normals[1].z));
				// Vec3 normal2 = Vec3(static_cast<float>(normals[2].x), static_cast<float>(normals[2].y), static_cast<float>(normals[2].z));
				//Vec3fxp16 normalx = normals[0]*bc_screen.x + normals[1]*bc_screen.y + normals[2]*bc_screen.z;
				// Vec3 normal0x = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
				// Vec3 normal1x = Vec3(static_cast<float>(normals[1].x), static_cast<float>(normals[1].y), static_cast<float>(normals[1].z));
				// Vec3 normal2x = Vec3(static_cast<float>(normals[2].x), static_cast<float>(normals[2].y), static_cast<float>(normals[2].z));
				
				// Vec3 normal = normals[0]*bc_screen.x + normals[1]*bc_screen.y + normals[2]*bc_screen.z;
				Vec3 normal = normals[0];
				normal = normal.getNormalized();
				// Vec3fxp16 normalx = Vec3fxp16(fxp16{normal.z}, fxp16{normal.y}, fxp16{normal.z});
				
				// Vec3fxp16 normalx = normals[0];
				// Vec3fxp16 normalx = normals[0]*bc_screen.x + normals[1]*bc_screen.y + normals[2]*bc_screen.z;
				
				// Vec3 normal = Vec3(static_cast<float>(normals[0].x), static_cast<float>(normals[0].y), static_cast<float>(normals[0].z));
				
				// if (normal.x > 1.01f) assert(false);
				// if (normal.y > 1.01f) assert(false);
				// if (normal.z > 1.01f) assert(false);
				// normal = normal.normalize();
				
				
				shade_fragmentf(canvas, p, normal);
				// canvas.draw(p.x, p.y, Vec3i(pz*255.0f, pz*255.0f, pz*255.0f));
				// canvas.draw(p.x, p.y, Vec3i(pz/256, pz/256, pz/256));
				canvas.depth_buffer[p.y][p.x] = pz;
			}
        }
    }
}
