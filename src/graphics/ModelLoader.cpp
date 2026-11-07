#include "graphics/ModelLoader.h"
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <iostream>

bool ModelLoader::LoadObj(const std::string& filepath, 
                          std::vector<Vertex>& outVertices, 
                          std::vector<unsigned int>& outIndices) 
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    // 1. Ask tinyobjloader to read the file
    bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filepath.c_str());

    if (!warn.empty()) {
        std::cout << "WARN: " << warn << std::endl;
    }
    if (!err.empty()) {
        std::cerr << "ERR: " << err << std::endl;
        return false;
    }
    if (!ret) {
        std::cerr << "Failed to load/parse .obj file: " << filepath << std::endl;
        return false;
    }

    // 2. Loop through every shape (a Blender object might have multiple parts)
    for (size_t s = 0; s < shapes.size(); s++) {
        size_t index_offset = 0;
        
        // Loop through every face (polygon) in the shape
        for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++) {
            int fv = shapes[s].mesh.num_face_vertices[f]; // Should be 3 for triangles

            // Loop through every vertex in that face
            for (size_t v = 0; v < fv; v++) {
                tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];

                Vertex vertex = {};

                // Get Position
                vertex.position[0] = attrib.vertices[3 * idx.vertex_index + 0];
                vertex.position[1] = attrib.vertices[3 * idx.vertex_index + 1];
                vertex.position[2] = attrib.vertices[3 * idx.vertex_index + 2];

                // Get Normal (if it exists, otherwise default to 0,1,0)
                if (idx.normal_index >= 0) {
                    vertex.normal[0] = attrib.normals[3 * idx.normal_index + 0];
                    vertex.normal[1] = attrib.normals[3 * idx.normal_index + 1];
                    vertex.normal[2] = attrib.normals[3 * idx.normal_index + 2];
                } else {
                    vertex.normal[0] = 0.0f; vertex.normal[1] = 1.0f; vertex.normal[2] = 0.0f;
                }

                // Assign the Special Blue Chick's colors procedurally from vertex height.
                // This lets one OBJ mesh have a blue body and a gold head/beak without
                // requiring separate meshes or vertex-color data authored in Blender.
                //
                // OBJ positions are stored as consecutive X, Y, Z values. The +1 index
                // selects Y, which is the vertical axis in this project's coordinate
                // system: smaller Y values are lower on the model, and larger values
                // are higher. The model is expected to place the body near Y=0 and its
                // head/beak above Y=1.2; adjust this cutoff if the OBJ's origin or scale
                // changes. This is a height threshold, not a distance from the origin.
                const float height = attrib.vertices[3 * idx.vertex_index + 1];
                constexpr float headColorCutoff = 1.2f;

                if (height < headColorCutoff) {
                    // Body: blue (RGB). More blue than red or green gives the body
                    // its intended saturated blue appearance under the scene lighting.
                    vertex.color[0] = 0.1f;
                    vertex.color[1] = 0.4f;
                    vertex.color[2] = 1.0f;
                } else {
                    // Head and beak: gold (RGB). Red plus green create a warm gold;
                    // zero blue keeps the result from shifting toward white.
                    vertex.color[0] = 1.0f;
                    vertex.color[1] = 0.84f;
                    vertex.color[2] = 0.0f;
                }

                outVertices.push_back(vertex);
                outIndices.push_back(static_cast<unsigned int>(outIndices.size()));
            }
            index_offset += fv;
        }
    }

    return true;
}
