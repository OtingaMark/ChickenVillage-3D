#ifndef CHARACTER_FACTORY_H
#define CHARACTER_FACTORY_H

#include "graphics/Mesh.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace CharacterFactory
{
    void createChicken(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 bodyColour,
        bool duck = false,
        bool baby = false,
        std::vector<Vertex>* headVertices = nullptr,
        std::vector<unsigned int>* headIndices = nullptr
    );

    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour,
        std::vector<Vertex>* headVertices = nullptr,
        std::vector<unsigned int>* headIndices = nullptr
    );
}

#endif
