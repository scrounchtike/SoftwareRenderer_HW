
#include <iostream>
#include <vector>
#include <cassert>
#include <limits>

#include "Canvas.hpp"
#include "Rasterizer.hpp"
#include "Clipper.hpp"

#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

const std::string TITLE = "Lumax Game Engine";
const unsigned int WIDTH = 640;
const unsigned int HEIGHT = 640;

void Update();
void Render();

std::vector<Vec3> vertices2;
std::vector<Vec3> normals2;
std::vector<Vec2> uv2;
std::vector<Vec3> vertices;
std::vector<Vec3> normals;
std::vector<Vec3fxp16> normals_fxp;
std::vector<Vec2> uv;
std::vector<unsigned int> indices;

Canvas canvas = Canvas(TITLE, WIDTH, HEIGHT);

void LoadOBJFile()
{
	// std::string inputfile = "/Users/Marc/Downloads/sphere.obj";
	// std::string inputfile = "/Users/Marc/Downloads/low-poly-sphere.obj";
	// std::string inputfile = "/Users/Marc/Documents/workspace/Lümax Demo/res/meshes/sorted_meshes/bunny.obj";
	std::string inputfile = "/Users/Marc/Emacs/OpenGL_Engine/res/models/cube.obj";
	// std::string inputfile = "/Users/Marc/Downloads/tinyobjloader-release/models/usemtl-issue-68.obj";
	tinyobj::ObjReaderConfig reader_config;
	reader_config.mtl_search_path = "./"; // Path to material files
	tinyobj::ObjReader reader;
	if (!reader.ParseFromFile(inputfile, reader_config))
	{
	  if (!reader.Error().empty())
	  {
		  std::cerr << "TinyObjReader: " << reader.Error() << std::endl;
	  }
		assert(false);
	}
	
	if (!reader.Warning().empty())
	{
		std::cout << "TinyObjReader: " << reader.Warning() << std::endl;
	}
	
	auto& attrib = reader.GetAttrib();
	auto& shapes = reader.GetShapes();
	auto& materials = reader.GetMaterials();
	
	// Loop over shapes
	for (size_t s = 0; s < shapes.size(); s++)
	{
		// Loop over faces(polygon)
		size_t index_offset = 0;
		for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++)
		{
			size_t fv = size_t(shapes[s].mesh.num_face_vertices[f]);

			// Loop over vertices in the face.
			for (size_t v = 0; v < fv; v++)
			{
				// access to vertex
				tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];
				float vx = (float)attrib.vertices[3*size_t(idx.vertex_index)+0];
				float vy = (float)attrib.vertices[3*size_t(idx.vertex_index)+1];
				float vz = (float)attrib.vertices[3*size_t(idx.vertex_index)+2];
				vertices.push_back(Vec3(vx, vy, vz));

				// Check if `normal_index` is zero or positive. negative = no normal data
				if (idx.normal_index >= 0)
				{
					float nx = (float)attrib.normals[3*size_t(idx.normal_index)+0];
					float ny = (float)attrib.normals[3*size_t(idx.normal_index)+1];
					float nz = (float)attrib.normals[3*size_t(idx.normal_index)+2];
					normals_fxp.push_back(Vec3fxp16(fxp16{nx}, fxp16{ny}, fxp16{nz}));
					normals.push_back(Vec3(nx, ny, nz));
				}

				// Check if `texcoord_index` is zero or positive. negative = no texcoord data
				if (idx.texcoord_index >= 0)
				{
					float tx = (float)attrib.texcoords[2*size_t(idx.texcoord_index)+0];
					float ty = (float)attrib.texcoords[2*size_t(idx.texcoord_index)+1];
				}

				// Optional: vertex colors
				// tinyobj::real_t red   = attrib.colors[3*size_t(idx.vertex_index)+0];
				// tinyobj::real_t green = attrib.colors[3*size_t(idx.vertex_index)+1];
				// tinyobj::real_t blue  = attrib.colors[3*size_t(idx.vertex_index)+2];
			}
			index_offset += fv;

			// per-face material
			shapes[s].mesh.material_ids[f];
		}
	}
}

void CreateSphere(int radius, int latitudes, int longitudes)
{
    if(longitudes < 3)
        longitudes = 3;
    if(latitudes < 2)
        latitudes = 2;

    float nx, ny, nz, lengthInv = 1.0f / radius;    // normal
    // Temporary vertex
    struct Vertex
    {
        float x, y, z, s, t; // Postion and Texcoords
    };

    float deltaLatitude = M_PI / latitudes;
    float deltaLongitude = 2 * M_PI / longitudes;
    float latitudeAngle;
    float longitudeAngle;

    // Compute all vertices first except normals
    for (int i = 0; i <= latitudes; ++i)
    {
        latitudeAngle = M_PI / 2 - i * deltaLatitude; /* Starting -pi/2 to pi/2 */
        float xy = radius * cosf(latitudeAngle);    /* r * cos(phi) */
        float z = radius * sinf(latitudeAngle);     /* r * sin(phi )*/

        /*
         * We add (latitudes + 1) vertices per longitude because of equator,
         * the North pole and South pole are not counted here, as they overlap.
         * The first and last vertices have same position and normal, but
         * different tex coords.
         */
        for (int j = 0; j <= longitudes; ++j)
        {
            longitudeAngle = j * deltaLongitude;

            Vertex vertex;
            vertex.x = xy * cosf(longitudeAngle);       /* x = r * cos(phi) * cos(theta)  */
            vertex.y = xy * sinf(longitudeAngle);       /* y = r * cos(phi) * sin(theta) */
            vertex.z = z;                               /* z = r * sin(phi) */
            vertex.s = (float)j/longitudes;             /* s */
            vertex.t = (float)i/latitudes;              /* t */
            vertices2.push_back(Vec3(vertex.x, vertex.y, vertex.z));
            uv2.push_back(Vec2(vertex.s, vertex.t));

            // normalized vertex normal
            nx = vertex.x * lengthInv;
            ny = vertex.y * lengthInv;
            nz = vertex.z * lengthInv;
            normals2.push_back(Vec3(nx, ny, nz));
        }
    }

    /*
     *  Indices
     *  k1--k1+1
     *  |  / |
     *  | /  |
     *  k2--k2+1
     */
    unsigned int k1, k2;
    for(int i = 0; i < latitudes; ++i)
    {
        k1 = i * (longitudes + 1);
        k2 = k1 + longitudes + 1;
        // 2 Triangles per latitude block excluding the first and last longitudes blocks
        for(int j = 0; j < longitudes; ++j, ++k1, ++k2)
        {
            if (i != 0)
            {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }

            if (i != (latitudes - 1))
            {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }

    // sphereVertices = vertices;
    // sphereNormals = normals;
    // sphereUVs = uv;
    // sphereIndices = indices;
}

Vec3fxp16 to_vec3fxp16(Vec3 a)
{
	return Vec3fxp16(fxp16{a.x}, fxp16{a.y}, fxp16{a.z});
}

Vec3 to_vec3(Vec3fxp16 a)
{
	return Vec3(static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z));
}

int main(int argc, const char * argv[])
{
	
	const uint32_t cube_indices[12*3] =
	{
		//Top
        0, 1, 3,
        3, 1, 2,
        //Bottom
        1, 5, 2,
        2, 5, 6,
        //Left
        5, 4, 6,
        6, 4, 7,
        //Right
        4, 0, 7,
        7, 0, 3,
        //Front
        3, 2, 7,
        7, 2, 6,
        //Back
        4, 5, 0,
        0, 5, 1
	};
	
	const float cube_vertices[8*3] =
	{
		-1, -1,  -1, //0
         1, -1,  -1, //1
         1,  1,  -1, //2
		-1,  1,  -1, //3
        -1, -1,   1, //4
         1, -1,   1, //5
         1,  1,   1, //6
		-1,  1,   1  //7
	};
	
	const float cube_normals[12*3] =
	{
		0,0,1,
		0,0,1,
		1,0,0,
		1,0,0,
		0,0,-1,
		0,0,-1,
		-1,0,0,
		-1,0,0,
		0,1,0,
		0,1,0,
		0,-1,0,
		0,-1,0
	};
	
	const fxp16 cube_normals_fxp[12*3] =
	{
		fxp16{0},fxp16{0},fxp16{1},
		fxp16{0},fxp16{0},fxp16{1},
		fxp16{1},fxp16{0},fxp16{0},
		fxp16{1},fxp16{0},fxp16{0},
		fxp16{0},fxp16{0},fxp16{-1},
		fxp16{0},fxp16{0},fxp16{-1},
		fxp16{-1},fxp16{0},fxp16{0},
		fxp16{-1},fxp16{0},fxp16{0},
		fxp16{0},fxp16{1},fxp16{0},
		fxp16{0},fxp16{1},fxp16{0},
		fxp16{0},fxp16{-1},fxp16{0},
		fxp16{0},fxp16{-1},fxp16{0}
	};
	
	/*
	for (int i = 0; i < 12; ++i)
	{
		uint32_t a = cube_indices[i*3+0];
		uint32_t b = cube_indices[i*3+1];
		uint32_t c = cube_indices[i*3+2];
		
		Vec3 va = Vec3(cube_vertices[a*3+0], cube_vertices[a*3+1], cube_vertices[a*3+2]);
		Vec3 vb = Vec3(cube_vertices[b*3+0], cube_vertices[b*3+1], cube_vertices[b*3+2]);
		Vec3 vc = Vec3(cube_vertices[c*3+0], cube_vertices[c*3+1], cube_vertices[c*3+2]);
		
		vertices.push_back(va);
		vertices.push_back(vb);
		vertices.push_back(vc);
		
		
		Vec3 vab = vb - va;
		Vec3 vac = vc - va;
		Vec3 normal = cross(vac, vab).normalize();
		
		normals.push_back(normal);
		normals.push_back(normal);
		normals.push_back(normal);
		
		
		
		// normals.push_back(Vec3(cube_normals[i*3+0], cube_normals[i*3+1], cube_normals[i*3+2]));
		// normals.push_back(Vec3(cube_normals[i*3+0], cube_normals[i*3+1], cube_normals[i*3+2]));
		// normals.push_back(Vec3(cube_normals[i*3+0], cube_normals[i*3+1], cube_normals[i*3+2]));
//		normals.push_back(to_vec3(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2])));
//		normals.push_back(to_vec3(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2])));
//		normals.push_back(to_vec3(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2])));
//
//		normals_fxp.push_back(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2]));
//		normals_fxp.push_back(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2]));
//		normals_fxp.push_back(Vec3fxp16(cube_normals_fxp[i*3+0], cube_normals_fxp[i*3+1], cube_normals_fxp[i*3+2]));
		
	}
	*/
	
	CreateSphere(1.0f, 12, 12);
	for (int i = 0; i < indices.size()/3; ++i)
	{
		uint32_t a = indices[i*3+0];
		uint32_t b = indices[i*3+1];
		uint32_t c = indices[i*3+2];
		
		vertices.push_back(vertices2[a]);
		vertices.push_back(vertices2[b]);
		vertices.push_back(vertices2[c]);
		
		normals.push_back(normals2[a]);
		normals.push_back(normals2[b]);
		normals.push_back(normals2[c]);
		normals_fxp.push_back(to_vec3fxp16(normals2[a]));
		normals_fxp.push_back(to_vec3fxp16(normals2[b]));
		normals_fxp.push_back(to_vec3fxp16(normals2[c]));
	}
	
	
	
	vertices.clear();
	normals.clear();
	normals_fxp.clear();
	LoadOBJFile();
	
	
	
	// 60 FPS loop
	auto current_time = std::chrono::high_resolution_clock::now();
	auto start_time = std::chrono::high_resolution_clock::now();
	auto timer_time = std::chrono::high_resolution_clock::now();
	const double frame_time = (1.0 / 60.0) * 1000.0;
	unsigned int fps_count = 0, update_count = 0;
	std::string title = "Software Renderer";
	while (!canvas.shouldClose())
	{
		current_time = std::chrono::high_resolution_clock::now();
		if (std::chrono::duration_cast<std::chrono::milliseconds>(current_time - start_time).count() >= frame_time)
		{
			Update();
			++update_count;
			Render();
			++fps_count;
			start_time = current_time;
		}
		
		if (std::chrono::duration_cast<std::chrono::milliseconds>(current_time - timer_time).count() >= 1000)
		{
			fps_count = 0;
			update_count = 0;
			timer_time = current_time;
		}
	}
	
	return 0;
}

Vec3i ScreenSpaceTransform(Vec3 vertex, float& depth)
{
	// vertex.x = 0.54f;
	// vertex.y = -0.22f;
	// vertex.z = 0.88f;
	// vertex.x = 1.0f;
	static uint32_t ss_width = 0x27F << 16;
	static uint32_t ss_height = 0x1DF << 16;
	//static uint32_t ss_width = 0x0140 << 16;
	//static uint32_t ss_height = 0x00F0 << 16;
	
	/*
	uint32_t vx32 = *(uint32_t*)((void*)&vertex.x);
	uint32_t vxsign = vx32 & 0x80000000;
	uint32_t vy32 = *(uint32_t*)((void*)&vertex.y);
	uint32_t vysign = vy32 & 0x80000000;
	if (vxsign) vertex.x = -vertex.x;
	if (vysign) vertex.y = -vertex.y;
	
	fxp16_16 fxvx = fxp16_16{vertex.x};
	fxp16_16 fxvy = fxp16_16{vertex.y};
	
	fxp16_16 fxp_width = fxp16_16{0x27F};
	fxp16_16 fxp_height = fxp16_16{0x1DF};
	
	fxp16_16 resx = fxvx * fxp_width;
	fxp16_16 resy = fxvy * fxp_height;
	
	int32_t iresx = static_cast<int32_t>(resx);
	int32_t iresy = static_cast<int32_t>(resy);
	if (vxsign) iresx = -iresx;
	if (vysign) iresy = -iresy;
	
	int32_t vix = iresx;
	int32_t viy = iresy;
	*/
	
 	uint32_t vx32 = *(uint32_t*)((void*)&vertex.x);
	uint32_t vxsign = vx32 & 0x80000000;
	int32_t xexp = (vx32 & 0x7F800000) >> 23;
	xexp -= 127;
	
	vx32 = (vx32 & 0x7FFFFF) >> 7; // 16-bit mantissa
	vx32 |= 0x10000;
	vx32 >>= std::abs(xexp);
	// if (xexp > 0) vx32 <<= std::abs(
	
	uint32_t vy32 = *(uint32_t*)((void*)&vertex.y);
	uint32_t vysign = vy32 & 0x80000000;
	int32_t yexp = (vy32 & 0x7F800000) >> 23;
	yexp -= 127;
	
	vy32 = (vy32 & 0x7FFFFF) >> 7; // 16 bit mantissa
	vy32 |= 0x10000;
	vy32 >>= std::abs(yexp);
	
	
	// vx32 |= 0x10000;
	
	// vy32 |= 0x10000;
	
	uint64_t resx64 = (uint64_t)vx32 * (uint64_t)ss_width;
	uint64_t resy64 = (uint64_t)vy32 * (uint64_t)ss_height;
	int32_t resx = (int32_t)(resx64 >> 32);
	int32_t resy = (int32_t)(resy64 >> 32);
	if (vxsign) resx = -resx;
	if (vysign) resy = -resy;
	
	int32_t vix = resx;
	int32_t viy = resy;
	
	vertex.z = vertex.z;
	
	// vertex.x =
	// vertex.x = vertex.x * 639.0f;
	// vertex.y = vertex.y * 479.0f;
	depth = vertex.z;
	// vertex.z = (vertex.z + 1.0f) / 2.0f;
	// vertex.z = vertex.z;
	// if (vertex.z < 0.7f) assert(false);
	// transformedVertices[i] = Vec3(trnVec3.x * WIDTH, trnVec3.y * HEIGHT, trnVec3.z);
	// transformedVertices[i] = Vec3(trnVec3.y * HEIGHT, trnVec3.x * WIDTH, trnVec3.z);
	Vec3i ss_pos(viy, vix, (unsigned int)(vertex.z));
	ss_pos.x = (ss_pos.x + WIDTH) >> 1;
	ss_pos.y = (ss_pos.y + HEIGHT) >> 1;
	// ss_pos.x = (ss_pos.x + 320) >> 1;
	// ss_pos.y = (ss_pos.y + 240) >> 1;
	return ss_pos;
}

Vec3 DivideW(Vec4 vertex)
{
	return Vec3(vertex.x/vertex.w, vertex.y/vertex.w, vertex.z/vertex.w);
}

Vec3fxp16 mulMatrixVectorFXP(Matrix4f mat, Vec3fxp16 v)
{
	Vec3 vf = Vec3((float)v.x, (float)v.y, (float)v.z);
	Vec3 resultf;
	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 3; ++j) {
			resultf[i] += mat.get(i, j) * vf[j];
		}
		resultf[i] += mat.get(i, 3);
		if (resultf[i] >= 1.0f+1e6)
			assert (false);
	}
	
	
	Vec3fxp16 result(fxp16{0},fxp16{0},fxp16{0});
	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 3; ++j) {
			result[i] += fxp16{mat.get(i, j)} * v[j];
		}
		result[i] += fxp16{mat.get(i, 3)};
	}
	return result;
}

void Update()
{
	glfwPollEvents();
	canvas.clear(Vec3(0,0,1));
	
	Matrix4f projection = Matrix4f().initProjection(70.0f, 0.5f, 100.0f);
	Matrix4f view = Matrix4f().initCamera(Vec3(0.0f, 0.0f, 1.0f), Vec3(0.0, 1.0f, 0.0f), Vec3(1.0f, 0.0f, 0.0f));
	static float angle = 0.0f;
	angle += 0.020f;
	float positionz = sin(angle) * 5.0f;
	Matrix4f transform = Matrix4f().initTranslation(0.0f, -2.0f, -6.0f).mul(Matrix4f().initRotationY(angle));
	// Matrix4f transform = Matrix4f().initTranslation(positionz, -2.0f, -6.0f).mul(Matrix4f().initRotationY(angle));
	// Matrix4f transform = Matrix4f().initTranslation(positionz, -2.0f, -16.0f).mul(Matrix4f().initRotationY(angle));
	// Matrix4f transform = Matrix4f().initTranslation(positionz, -2.0f, -6.0f);
	
	// Matrix4f invtransform = Matrix4f().initTranslation(-positionz, 2.0f, 10.0f).mul(Matrix4f().initRotationY(angle).transpose());
	// Matrix4f invtransform = Matrix4f().initTranslation(-positionz, 2.0f, 16.0f).mul(Matrix4f().initRotationY(angle).transpose());
	Matrix4f invtransform = Matrix4f().initTranslation(-positionz, 2.0f, 6.0f).mul(Matrix4f().initRotationY(angle).transpose());
	
	Matrix4f modelview = view.mul(invtransform);
	// Matrix4f normal_transform = modelview.transpose();
	Matrix4f normal_transform = invtransform.transpose();
	
	
	/*
	Vector2f texCoords[4] =
	{
		Vector2f(0, 0),
		Vector2f(1, 0),
		Vector2f(1, 1),
		Vector2f(0, 1)
	};
	*/
	
	
	std::vector<Vertex> clippedVertices;
	// Vec3 transformedVertices[8];
	// Matrix4f fullMatrix = projection.mul(view.mul(transform));
	Matrix4f fullMatrix = projection.mul(view.mul(transform));
	for (int i = 0; i < vertices.size()/3; ++i)
	{
		// Vec4 vertex(cube_vertices[i*3+0], cube_vertices[i*3+1], cube_vertices[i*3+2], 1.0f);
		Vec3 vertex1_3 = vertices[i*3+0];
		Vec3 vertex2_3 = vertices[i*3+1];
		Vec3 vertex3_3 = vertices[i*3+2];
		
		
		Vec4 vertex1(vertex1_3.x, vertex1_3.y, vertex1_3.z, 1.0f);
		vertex1 = Matrix4f::mulPoint(fullMatrix, vertex1);
		Vec4 vertex2(vertex2_3.x, vertex2_3.y, vertex2_3.z, 1.0f);
		vertex2 = Matrix4f::mulPoint(fullMatrix, vertex2);
		Vec4 vertex3(vertex3_3.x, vertex3_3.y, vertex3_3.z, 1.0f);
		vertex3 = Matrix4f::mulPoint(fullMatrix, vertex3);
		// vec4 = projection * view * transform * vertex
		// Vec4 trnVec = Matrix4f::mulPoint(fullMatrix, vertex);
		// vertex = Matrix4f::mulPoint(transform, vertex);
		// Vec4 v2 = Matrix4f::mulPoint(view, v1);
		
		// Normal Transform
		// Vec3 normal = normals[i];
		
		
		// Vec3 normal(cube_normals[i*3+0], cube_normals[i*3+1], cube_normals[i*3+2]);
		/*
		Vec3fxp16 normal1x1 = normals_fxp[i*3+0];
		Vec3fxp16 normal2x1 = normals_fxp[i*3+1];
		Vec3fxp16 normal3x1 = normals_fxp[i*3+2];
		// normal1 = normal_transform.mulPoint(normal1);
		// normal2 = normal_transform.mulPoint(normal2);
		// normal3 = normal_transform.mulPoint(normal3);
		normal1x1 = mulMatrixVectorFXP(normal_transform, normal1x1);
		normal2x1 = mulMatrixVectorFXP(normal_transform, normal2x1);
		normal3x1 = mulMatrixVectorFXP(normal_transform, normal3x1);
		*/
		Vec3 normal1 = normals[i*3+0];
		Vec3 normal2 = normals[i*3+1];
		Vec3 normal3 = normals[i*3+2];
		Vec3 normal1f = Matrix4f::mulPoint(normal_transform, normal1);
		Vec3 normal2f = Matrix4f::mulPoint(normal_transform, normal2);
		Vec3 normal3f = Matrix4f::mulPoint(normal_transform, normal3);
		
		Vec3fxp16 normal1x1 = Vec3fxp16(fxp16{normal1f.x}, fxp16{normal1f.y}, fxp16{normal1f.z});
		Vec3fxp16 normal2x1 = Vec3fxp16(fxp16{normal2f.x}, fxp16{normal2f.y}, fxp16{normal2f.z});
		Vec3fxp16 normal3x1 = Vec3fxp16(fxp16{normal3f.x}, fxp16{normal3f.y}, fxp16{normal3f.z});
		
		Vec3_x16 normal1x = Vec3_x16(normal1x1.x.raw_value(), normal1x1.y.raw_value(), normal1x1.z.raw_value());
		Vec3_x16 normal2x = Vec3_x16(normal2x1.x.raw_value(), normal2x1.y.raw_value(), normal2x1.z.raw_value());
		Vec3_x16 normal3x = Vec3_x16(normal3x1.x.raw_value(), normal3x1.y.raw_value(), normal3x1.z.raw_value());
		
		/*
		Vec3 normal1 = normals[i*3+0];
		Vec3 normal2 = normals[i*3+1];
		Vec3 normal3 = normals[i*3+2];
		normal1 = normal_transform.mulPoint(normal1);
		normal2 = normal_transform.mulPoint(normal2);
		normal3 = normal_transform.mulPoint(normal3);
		*/
		// Vec3 normal1 = Vec3(static_cast<float>(normal1x.x), static_cast<float>(normal1x.y), static_cast<float>(normal1x.z));
		// Vec3 normal2 = Vec3(static_cast<float>(normal2x.x), static_cast<float>(normal2x.y), static_cast<float>(normal2x.z));
		// Vec3 normal3 = Vec3(static_cast<float>(normal3x.x), static_cast<float>(normal3x.y), static_cast<float>(normal3x.z));
		
		
		// Vec3 normal1 = Vec3(static_cast<float>(normal1x.x), static_cast<float>(normal1x.y), static_cast<float>(normal1x.z));
		// Vec3 normal2 = Vec3(static_cast<float>(normal2x.x), static_cast<float>(normal2x.y), static_cast<float>(normal2x.z));
		// Vec3 normal3 = Vec3(static_cast<float>(normal3x.x), static_cast<float>(normal3x.y), static_cast<float>(normal3x.z));
		
		// if (normal1.getLength() > 1.0f) assert(false);
		// if (normal2.getLength() > 1.0f) assert(false);
		// if (normal3.getLength() > 1.0f) assert(false);
		
		// Clipping
		/*
		std::vector<Vertex> vertices;
		vertices.push_back(Vertex{Vec4(-2.5f, 0.5f, 0.5f, 2.0f), Vec2(0,0), normal1});
		vertices.push_back(Vertex{Vec4(0.4f, 0.5f, 0.5f, 2.0f), Vec2(0,0), normal2});
		vertices.push_back(Vertex{Vec4(0.4f, 0.8f, 0.5f, 2.0f), Vec2(0,0), normal3});
		std::vector<Vertex> result;
		bool x_not_clipped = ClipTriangleAxis(vertices, 0, result);
		bool y_not_clipped = ClipTriangleAxis(result, 1, result);
		bool z_not_clipped = ClipTriangleAxis(result, 2, result);
		
		vertex1 = result[0].position;
		vertex2 = result[1].position;
		vertex3 = result[2].position;
		*/
		
		std::vector<Vertex> vertices;
		vertices.push_back(Vertex{vertex1, Vec2(0,0), normal1x});
		vertices.push_back(Vertex{vertex2, Vec2(0,0), normal2x});
		vertices.push_back(Vertex{vertex3, Vec2(0,0), normal3x});
		
		// clippedVertices.push_back(vertices[0]);
		// clippedVertices.push_back(vertices[1]);
		// clippedVertices.push_back(vertices[2]);
		
		
		std::vector<Vertex> result;
		ClipTriangleAxis(vertices, 0, result);
		ClipTriangleAxis(result, 1, result);
		ClipTriangleAxis(result, 2, result);
		// if (!x_not_clipped || !y_not_clipped || !z_not_clipped)
		//	continue;
		if (result.size() == 0)
			continue;
		
		clippedVertices.push_back(result[0]);
		clippedVertices.push_back(result[1]);
		clippedVertices.push_back(result[2]);
		Vertex last = result[2];
		for (int i = 3; i < result.size(); ++i)
		{
			clippedVertices.push_back(result[0]);
			clippedVertices.push_back(last);
			clippedVertices.push_back(result[i]);
			last = result[i];
		}
		
		
		// assert(result.size() == 3);
		// vertex1 = result[0].position;
		// vertex2 = result[1].position;
		// vertex3 = result[2].position;
		
		
		//clippedVertices.push_back(Vertex{vertex1, Vec2(0,0), normal1});
		//clippedVertices.push_back(Vertex{vertex2, Vec2(0,0), normal2});
		//clippedVertices.push_back(Vertex{vertex3, Vec2(0,0), normal3});
		
	}
	
	std::vector<Vec3i> transformedVertices;
	std::vector<Vec3_x16> transformedNormals;
	// std::vector<Vec3> transformedNormals;
	std::vector<float> transformedDepths;
	for (int i = 0; i < clippedVertices.size()/3; ++i)
	{
		Vec4 vertex1 = clippedVertices[i*3+0].position;
		Vec4 vertex2 = clippedVertices[i*3+1].position;
		Vec4 vertex3 = clippedVertices[i*3+2].position;
		
		Vec3_x16 normal1x = clippedVertices[i*3+0].normal;
		Vec3_x16 normal2x = clippedVertices[i*3+1].normal;
		Vec3_x16 normal3x = clippedVertices[i*3+2].normal;
		// Vec3 normal1 = clippedVertices[i*3+0].normal;
		// Vec3 normal2 = clippedVertices[i*3+1].normal;
		// Vec3 normal3 = clippedVertices[i*3+2].normal;
		
		
		// Vec3fxp16 normal1x = Vec3fxp16(fxp16{normal1.x}, fxp16{normal1.y}, fxp16{normal1.z});
		// Vec3fxp16 normal2x = Vec3fxp16(fxp16{normal2.x}, fxp16{normal2.y}, fxp16{normal2.z});
		// Vec3fxp16 normal3x = Vec3fxp16(fxp16{normal3.x}, fxp16{normal3.y}, fxp16{normal3.z});
		
		// std::cout << vertex1.z << " / " << vertex1.w << std::endl;
		// Division by w (NDC)
		Vec3 trnVertex1 = DivideW(vertex1);
		Vec3 trnVertex2 = DivideW(vertex2);
		Vec3 trnVertex3 = DivideW(vertex3);
		// std::cout << "z:" << trnVertex1.z << " " << trnVertex2.z << " " << trnVertex3.z << std::endl;
		
		//Vec4 trnVec = vertex;
		//trnVec.x /= trnVec.w;
		//trnVec.y /= trnVec.w;
		//trnVec.z /= trnVec.w;
		
		// Screen space transformation
		// Bring to (0,0,0) -- (1,1,1) range
		// Vec3 trnVec3 = trnVec.xyz();
		/*
		trnVec3.x  = trnVec3.x  * HEIGHT;
		trnVec3.y  = trnVec3.y  * WIDTH;
		trnVec3.z  = trnVec3.z  * 16384.0f;
		// transformedVertices[i] = Vec3(trnVec3.x * WIDTH, trnVec3.y * HEIGHT, trnVec3.z);
		// transformedVertices[i] = Vec3(trnVec3.y * HEIGHT, trnVec3.x * WIDTH, trnVec3.z);
		Vec3i ss_pos((unsigned int)(trnVec3.y), (unsigned int)(trnVec3.x), (unsigned int)(trnVec3.z));
		ss_pos.x = (ss_pos.x + HEIGHT) >> 1;
		ss_pos.y = (ss_pos.y + WIDTH) >> 1;
		*/
		
		float depth1, depth2, depth3;
		Vec3i ss_pos1 = ScreenSpaceTransform(trnVertex1, depth1);
		Vec3i ss_pos2 = ScreenSpaceTransform(trnVertex2, depth2);
		Vec3i ss_pos3 = ScreenSpaceTransform(trnVertex3, depth3);
		
		// Backface culling
		Vec2i ab = ss_pos2.xyi() - ss_pos1.xyi();
		Vec2i ac = ss_pos3.xyi() - ss_pos1.xyi();
		int sign = ab.x * ac.y - ac.x * ab.y;
		if (sign > 0)
			continue;
		
		transformedVertices.push_back(ss_pos1);
		transformedVertices.push_back(ss_pos2);
		transformedVertices.push_back(ss_pos3);
		transformedDepths.push_back(depth1);
		transformedDepths.push_back(depth2);
		transformedDepths.push_back(depth3);
		
		transformedNormals.push_back(normal1x);
		transformedNormals.push_back(normal2x);
		transformedNormals.push_back(normal3x);
		
	}
	
	// for (int i = 0; i < vertices.size()/3; ++i)
	for (int i = 0; i < transformedVertices.size()/3; ++i)
	{
		Vec3i va = transformedVertices[i*3+0];
		Vec3i vb = transformedVertices[i*3+1];
		Vec3i vc = transformedVertices[i*3+2];
		Vec2i pts[3] = { va.xyi(), vb.xyi(), vc.xyi() };
		
		
		// Rasterization
		// std::vector<Vec2i> fragments;
		// Vec3 normalA = normals[a];
		// normal = normal_transform.mulPoint(normal);
		
		Vec3_x16 normalA = transformedNormals[i*3+0];
		Vec3_x16 normalB = transformedNormals[i*3+1];
		Vec3_x16 normalC = transformedNormals[i*3+2];
		
		// Vec3 normalA = transformedNormals[i*3+0];
		// Vec3 normalB = transformedNormals[i*3+1];
		// Vec3 normalC = transformedNormals[i*3+2];
		
		
		// Vec3 normalA = cube_normals[a];
		// Vec3 normalA = normals[a];
		// Vec3 normalA = normals[a];
		
		// Vec3 normal(cube_normals[i*3+0], cube_normals[i*3+1], cube_normals[i*3+2]);
		// Vec3 trn_normal = normal_transform.mulPoint(normal);
		
		// Vec3fxp16 normals[3] = { normalA, normalB, normalC };
		Vec3_x16 normals[3] = { normalA, normalB, normalC };
		// float pts_z[3] = { (float)va.z/(float)((unsigned)0x0FFFFFFF), (float)vb.z/(float)((unsigned)0x0FFFFFFF), (float)vc.z/(float)((unsigned)0x0FFFFFFF) };
		
		float d1 = transformedDepths[i*3+0];
		float d2 = transformedDepths[i*3+1];
		float d3 = transformedDepths[i*3+2];
		float pts_z[3] = { d1, d2, d3 };
		
		
		// Vec3 normals[3] = { normalA, normalB, normalC };
		// Rasterizef(canvas, pts, pts_z, normals, WIDTH, HEIGHT);
		Rasterize(canvas, pts, normals, WIDTH, HEIGHT);
		// Wireframe
		// canvas.drawLine(va, vb, Vec3(0,255,0));
		// canvas.drawLine(vb, vc, Vec3(0,255,0));
		// canvas.drawLine(vc, va, Vec3(0,255,0));
		
		/*
		std::cout << "Triangle " << i << std::endl;
		std::cout << va.x << " " << vb.y << std::endl;
		std::cout << vb.x << " " << vc.y << std::endl;
		std::cout << vc.x << " " << va.y << std::endl;
		*/
		// canvas.drawLine(va, vb, Vec3(0,255,0));
		// canvas.drawLine(vb, vc, Vec3(0,255,0));
		// canvas.drawLine(vc, va, Vec3(0,255,0));
	}
	
	// canvas.drawLine(Vec2i(10,10), Vec2i(100, 50), Vec3i(255,0,0));
	canvas.update();
}

void Render()
{
	
	canvas.render();
}
