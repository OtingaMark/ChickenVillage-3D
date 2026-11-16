#include "graphics/CharacterFactory.h"

#include "graphics/ModelLoader.h"

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    void addEllipsoid(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 centre,
        glm::vec3 dimensions,
        glm::vec3 colour,
        int rings = 8,
        int sectors = 12
    )
    {
        unsigned int start = static_cast<unsigned int>(vertices.size());

        for (int i = 0; i <= rings; ++i)
        {
            float phi = glm::pi<float>() * static_cast<float>(i) / rings;

            for (int j = 0; j <= sectors; ++j)
            {
                float theta = 2.0f * glm::pi<float>() * static_cast<float>(j) / sectors;

                glm::vec3 normal(
                    std::sin(phi) * std::cos(theta),
                    std::cos(phi),
                    std::sin(phi) * std::sin(theta)
                );

                glm::vec3 position = centre + normal * dimensions;

                vertices.push_back({
                    position,
                    colour,
                    glm::normalize(
                        glm::vec3(
                            normal.x / dimensions.x,
                            normal.y / dimensions.y,
                            normal.z / dimensions.z
                        )
                    )
                });
            }
        }

        for (int i = 0; i < rings; ++i)
        {
            for (int j = 0; j < sectors; ++j)
            {
                unsigned int a = start + i * (sectors + 1) + j;
                unsigned int b = a + sectors + 1;

                indices.insert(indices.end(), {
                    a, b, a + 1,
                    a + 1, b, b + 1
                });
            }
        }
    }

    void addCuboid(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 centre,
        glm::vec3 dimensions,
        glm::vec3 colour
    )
    {
        glm::vec3 p[8];

        for (int i = 0; i < 8; ++i)
        {
            p[i] = centre + glm::vec3(
                (i & 1) ? dimensions.x : -dimensions.x,
                (i & 2) ? dimensions.y : -dimensions.y,
                (i & 4) ? dimensions.z : -dimensions.z
            );
        }

        const unsigned int faces[6][4] = {
            {0, 2, 3, 1},
            {4, 5, 7, 6},
            {0, 1, 5, 4},
            {2, 6, 7, 3},
            {0, 4, 6, 2},
            {1, 3, 7, 5}
        };

        const glm::vec3 normals[6] = {
            {0, 0, -1},
            {0, 0, 1},
            {0, -1, 0},
            {0, 1, 0},
            {-1, 0, 0},
            {1, 0, 0}
        };

        for (int face = 0; face < 6; ++face)
        {
            unsigned int base = static_cast<unsigned int>(vertices.size());

            for (int corner = 0; corner < 4; ++corner)
            {
                vertices.push_back({
                    p[faces[face][corner]],
                    colour,
                    normals[face]
                });
            }

            indices.insert(indices.end(), {
                base, base + 1, base + 2,
                base, base + 2, base + 3
            });
        }
    }
}

namespace CharacterFactory
{
    void createChicken(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 bodyColour
    )
    {
        vertices.clear();
        indices.clear();

        glm::vec3 featherColour = bodyColour * 0.78f;
        glm::vec3 wingColour = bodyColour * 0.88f;
        glm::vec3 beakColour(1.0f, 0.48f, 0.04f);
        glm::vec3 legColour(0.85f, 0.35f, 0.04f);
        glm::vec3 eyeColour(0.025f, 0.018f, 0.012f);

        addEllipsoid(vertices, indices, glm::vec3(0.0f, 0.48f, 0.0f), glm::vec3(0.53f, 0.43f, 0.38f), bodyColour);
        addEllipsoid(vertices, indices, glm::vec3(0.35f, 0.91f, 0.0f), glm::vec3(0.31f, 0.32f, 0.29f), bodyColour);
        addEllipsoid(vertices, indices, glm::vec3(-0.02f, 0.55f, 0.34f), glm::vec3(0.34f, 0.20f, 0.10f), wingColour);
        addEllipsoid(vertices, indices, glm::vec3(-0.02f, 0.55f, -0.34f), glm::vec3(0.34f, 0.20f, 0.10f), wingColour);
        addEllipsoid(vertices, indices, glm::vec3(-0.48f, 0.75f, 0.0f), glm::vec3(0.12f, 0.23f, 0.12f), featherColour);
        addEllipsoid(vertices, indices, glm::vec3(0.32f, 1.23f, 0.0f), glm::vec3(0.13f, 0.12f, 0.13f), glm::vec3(0.82f, 0.08f, 0.08f));
        addEllipsoid(vertices, indices, glm::vec3(0.67f, 0.86f, 0.0f), glm::vec3(0.19f, 0.09f, 0.11f), beakColour);
        addEllipsoid(vertices, indices, glm::vec3(0.48f, 1.00f, 0.255f), glm::vec3(0.055f, 0.065f, 0.035f), eyeColour, 6, 8);
        addEllipsoid(vertices, indices, glm::vec3(0.48f, 1.00f, -0.255f), glm::vec3(0.055f, 0.065f, 0.035f), eyeColour, 6, 8);

        addCuboid(vertices, indices, glm::vec3(0.02f, 0.08f, 0.17f), glm::vec3(0.045f, 0.17f, 0.045f), legColour);
        addCuboid(vertices, indices, glm::vec3(0.02f, 0.08f, -0.17f), glm::vec3(0.045f, 0.17f, 0.045f), legColour);
        addCuboid(vertices, indices, glm::vec3(0.13f, -0.08f, 0.17f), glm::vec3(0.16f, 0.045f, 0.09f), legColour);
        addCuboid(vertices, indices, glm::vec3(0.13f, -0.08f, -0.17f), glm::vec3(0.16f, 0.045f, 0.09f), legColour);
    }

    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour
    )
    {
        if (ModelLoader::LoadObj(path, vertices, indices))
        {
            std::cout << "Loaded model: " << path << '\n';
            return true;
        }

        std::cout << "Using generated character for: " << path << '\n';
        createChicken(vertices, indices, fallbackColour);
        return false;
    }
}
