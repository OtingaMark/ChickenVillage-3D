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
        // Lower tessellation keeps the birds' feathered surfaces visibly faceted
        // under the warm trailer lighting instead of looking like plastic toys.
        int rings = 10,
        int sectors = 14,
        float rotationZ = 0.0f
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

                glm::vec3 local = normal * dimensions;
                // A small Z rotation angles the layered wing and tail feathers.
                const float c = std::cos(rotationZ);
                const float s = std::sin(rotationZ);
                glm::vec3 position = centre + glm::vec3(
                    local.x * c - local.y * s,
                    local.x * s + local.y * c,
                    local.z
                );
                glm::vec3 rotatedNormal(
                    normal.x * c - normal.y * s,
                    normal.x * s + normal.y * c,
                    normal.z
                );

                glm::vec3 surfaceNormal=glm::normalize(
                    glm::vec3(
                        rotatedNormal.x / dimensions.x,
                        rotatedNormal.y / dimensions.y,
                        rotatedNormal.z / dimensions.z
                    )
                );
                surfaceNormal=glm::round(surfaceNormal*4.0f)*0.25f;
                if(glm::dot(surfaceNormal,surfaceNormal)<0.05f)
                    surfaceNormal=glm::normalize(rotatedNormal);
                else
                    surfaceNormal=glm::normalize(surfaceNormal);

                vertices.push_back({
                    position,
                    colour,
                    surfaceNormal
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
        glm::vec3 bodyColour,
        bool duck,
        bool baby,
        std::vector<Vertex>* headVertices,
        std::vector<unsigned int>* headIndices
    )
    {
        vertices.clear();
        indices.clear();
        std::vector<Vertex> animatedHeadVertices;
        std::vector<unsigned int> animatedHeadIndices;
        std::vector<Vertex>& headV=headVertices ? *headVertices : animatedHeadVertices;
        std::vector<unsigned int>& headIx=headIndices ? *headIndices : animatedHeadIndices;
        headV.clear();
        headIx.clear();

        glm::vec3 featherColour = glm::clamp(bodyColour * 0.78f, glm::vec3(0.0f), glm::vec3(1.0f));
        glm::vec3 wingColour = glm::clamp(bodyColour * 0.90f, glm::vec3(0.0f), glm::vec3(1.0f));
        glm::vec3 beakColour(1.0f, 0.48f, 0.04f);
        glm::vec3 eyeColour(0.025f, 0.018f, 0.012f);

        // A rounded breast and neck replace the old cube-based silhouette.
        addEllipsoid(vertices, indices, glm::vec3(0.0f, 0.50f, 0.0f),
                     baby ? glm::vec3(0.48f,0.40f,0.39f) : glm::vec3(0.57f,0.45f,0.42f), bodyColour);
        addEllipsoid(vertices, indices, glm::vec3(0.25f, 0.60f, 0.0f),
                     baby ? glm::vec3(0.27f,0.30f,0.27f) : glm::vec3(0.34f,0.34f,0.33f),
                     glm::clamp(bodyColour * 1.12f, glm::vec3(0.0f), glm::vec3(1.0f)));
        const glm::vec3 headColour=duck
            ? glm::clamp(bodyColour*1.16f+glm::vec3(0.05f,0.04f,0.01f),glm::vec3(0.0f),glm::vec3(1.0f))
            : bodyColour;
        addEllipsoid(headV, headIx, glm::vec3(0.30f, baby ? 0.91f : 0.88f, 0.0f),
                     baby ? glm::vec3(0.35f,0.36f,0.31f) : glm::vec3(0.29f,0.31f,0.27f),headColour);

        // Rounded wings have small overlapping feather vanes along their edges.
        for (float side : {-1.0f, 1.0f})
        {
            addEllipsoid(vertices, indices, {-0.03f,0.53f,side*0.34f}, {0.34f,0.21f,0.12f}, wingColour);
            for (int feather=0; feather<5; ++feather)
            {
                const float x=-0.31f+feather*0.13f;
                const float y=0.39f+feather*0.035f;
                const glm::vec3 tint=glm::clamp(wingColour*(0.88f+0.035f*feather),glm::vec3(0.0f),glm::vec3(1.0f));
                addEllipsoid(vertices,indices,{x,y,side*0.435f},{0.15f,0.065f,0.045f},tint,10,16,0.18f);
            }
        }

        // Three tapered tail plumes and a few back feathers break up the body outline.
        for (int feather=0; feather<3; ++feather)
        {
            const float side=static_cast<float>(feather-1);
            addEllipsoid(vertices,indices,{-0.49f,0.69f+0.09f*(1.0f-std::abs(side)),side*0.13f},
                         {0.25f,0.085f,0.075f},featherColour,12,16,0.52f);
        }
        for (int feather=0; feather<4; ++feather)
        {
            addEllipsoid(vertices,indices,{-0.20f+feather*0.11f,0.84f,-0.02f},
                         {0.16f,0.055f,0.12f},wingColour*0.92f,10,14,-0.22f);
        }

        // Comb, wattles, cheeks, eyes and a rounded bill give the head a bird-like profile.
        if(!duck)
        {
            const glm::vec3 comb(0.78f,0.07f,0.08f);
            addEllipsoid(headV, headIx, glm::vec3(0.22f, 1.17f, 0.0f), glm::vec3(0.11f, 0.14f, 0.12f), comb);
            addEllipsoid(headV, headIx, glm::vec3(0.33f, 1.20f, 0.0f), glm::vec3(0.10f, 0.13f, 0.11f), comb);
            addEllipsoid(headV, headIx, glm::vec3(0.43f, 1.15f, 0.0f), glm::vec3(0.085f, 0.10f, 0.09f), comb);
            addEllipsoid(headV, headIx, glm::vec3(0.60f, 0.73f, 0.0f), glm::vec3(0.07f, 0.13f, 0.08f), comb);
        }
        // Ducks have broad, flatter bills; chickens retain the short rounded beak.
        addEllipsoid(headV, headIx, glm::vec3(0.56f, 0.86f, 0.0f),
                     duck ? glm::vec3(0.25f,0.075f,0.15f) : glm::vec3(0.20f,0.09f,0.12f), beakColour);
        for (float side : {-1.0f,1.0f})
        {
            addEllipsoid(headV,headIx,{0.39f,0.91f,side*0.238f},{0.075f,0.085f,0.045f},{0.97f,0.94f,0.83f},10,16);
            addEllipsoid(headV,headIx,{0.42f,0.91f,side*0.275f},{0.038f,0.052f,0.025f},eyeColour,10,16);
            addEllipsoid(headV,headIx,{0.42f,0.93f,side*0.294f},{0.014f,0.018f,0.010f},{1.0f,1.0f,1.0f},8,12);
        }

        if(!headVertices || !headIndices)
        {
            const unsigned int base=static_cast<unsigned int>(vertices.size());
            vertices.insert(vertices.end(),headV.begin(),headV.end());
            for(unsigned int index:headIx) indices.push_back(base+index);
        }
        // The head is a separate mesh so the neck can nod during every stride.
    }

    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour,
        std::vector<Vertex>* headVertices,
        std::vector<unsigned int>* headIndices
    )
    {
        // The checked-in OBJ files are cuboid placeholders. Use the rounded,
        // feather-layered mesh until artist-authored character models are supplied.
        std::cout << "Using organic procedural character for: " << path << '\n';
        const bool isDuck=path.find("Duck")!=std::string::npos;
        const bool isBaby=path.find("Baby")!=std::string::npos;
        createChicken(vertices, indices, fallbackColour, isDuck, isBaby, headVertices, headIndices);
        return true;
    }
}
