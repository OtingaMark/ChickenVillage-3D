#ifndef CHARACTER_FACTORY_H
#define CHARACTER_FACTORY_H

#include "graphics/Mesh.h"

#include <glm/glm.hpp>

#include <array>
#include <string>
#include <vector>

namespace CharacterFactory
{
    // Builds the procedural bird body plus optional independently animated parts.
    void createChicken(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 bodyColour,
        bool duck = false,
        bool baby = false,
        std::vector<Vertex>* headVertices = nullptr,
        std::vector<unsigned int>* headIndices = nullptr,
        std::array<std::vector<Vertex>,2>* wingVertices = nullptr,
        std::array<std::vector<unsigned int>,2>* wingIndices = nullptr
    );

    // Keeps the OBJ path-based scene interface while supplying procedural fallback birds.
    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour,
        std::vector<Vertex>* headVertices = nullptr,
        std::vector<unsigned int>* headIndices = nullptr,
        std::array<std::vector<Vertex>,2>* wingVertices = nullptr,
        std::array<std::vector<unsigned int>,2>* wingIndices = nullptr
    );
}

#endif
