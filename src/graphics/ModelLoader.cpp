#include "graphics/ModelLoader.h"

// Uses tinyobjloader to expand OBJ faces into the renderer's indexed vertex format.
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <iostream>

bool ModelLoader::LoadObj(const std::string& filepath, 
                          std::vector<Vertex>& outVertices, 
                          std::vector<unsigned int>& outIndices,
                          float headColorCutoff)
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

                // Smart Loader selects the height boundary and palette from the model
                // filename, allowing all four bird models to share one OBJ loader.
                // Unknown names retain the caller-provided cutoff and blue/gold palette.
                float heightCutoff = headColorCutoff;
                float bodyColor[3] = {0.1f, 0.4f, 1.0f};
                float upperColor[3] = {1.0f, 0.84f, 0.0f};

                if (filepath.find("Duck") != std::string::npos) {
                    // Give the villain duck a murky purple body and toxic neon-green
                    // head/beak. The high-contrast palette makes its role feel
                    // deliberately sinister and visually distinct from the chicks.
                    heightCutoff = 0.8f;
                    bodyColor[0] = 0.2f;
                    bodyColor[1] = 0.1f;
                    bodyColor[2] = 0.3f;
                    upperColor[0] = 0.2f;
                    upperColor[1] = 1.0f;
                    upperColor[2] = 0.2f;
                } else if (filepath.find("Baby") != std::string::npos) {
                    // The smaller baby uses a lower Y boundary for its blue body
                    // and gold head/beak.
                    heightCutoff = 0.5f;
                } else if (filepath.find("Adult") != std::string::npos) {
                    // Blender-scaled adult geometry places its gold head higher up.
                    heightCutoff = 3.5f;
                } else if (filepath.find("Regular") != std::string::npos) {
                    // The regular chicken has a white body and orange head/comb.
                    heightCutoff = 1.5f;
                    bodyColor[0] = 1.0f;
                    bodyColor[1] = 1.0f;
                    bodyColor[2] = 1.0f;
                    upperColor[0] = 1.0f;
                    upperColor[1] = 0.65f;
                    upperColor[2] = 0.0f;
                }

                // OBJ positions are consecutive X, Y, Z values. The +1 index selects
                // Y, the vertical axis here. Vertices below the model-specific cutoff
                // are the body; vertices at or above it are the head, beak, or comb.
                const float height = attrib.vertices[3 * idx.vertex_index + 1];
                const float* selectedColor =
                    (height < heightCutoff) ? bodyColor : upperColor;
                for (int channel = 0; channel < 3; ++channel) {
                    vertex.color[channel] = selectedColor[channel];
                }

                outVertices.push_back(vertex);
                outIndices.push_back(static_cast<unsigned int>(outIndices.size()));
            }
            index_offset += fv;
        }
    }

    return true;
}
