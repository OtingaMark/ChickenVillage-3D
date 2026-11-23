#ifndef MODEL_LOADER_H
#define MODEL_LOADER_H

#include "graphics/Mesh.h"
#include <string>
#include <vector>

// Reads OBJ geometry and converts it into the renderer's indexed Vertex layout.
class ModelLoader {
public:
    // ELI5: This function takes a file path (e.g., "assets/chick.obj"),
    // reads the file, and fills our vertices and indices vectors.
    static bool LoadObj(const std::string& filepath, 
                        std::vector<Vertex>& outVertices, 
                        std::vector<unsigned int>& outIndices,
                        float headColorCutoff = 3.5f);
};

#endif
