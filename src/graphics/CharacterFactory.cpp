#include "graphics/CharacterFactory.h"

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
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
        std::vector<unsigned int>* headIndices,
        std::array<std::vector<Vertex>,2>* wingVertices,
        std::array<std::vector<unsigned int>,2>* wingIndices
    )
    {
        vertices.clear();
        indices.clear();
        std::vector<Vertex> animatedHeadVertices;
        std::vector<unsigned int> animatedHeadIndices;
        std::array<std::vector<Vertex>,2> animatedWings;
        std::array<std::vector<unsigned int>,2> animatedWingIndices;
        std::vector<Vertex>& headV=headVertices ? *headVertices : animatedHeadVertices;
        std::vector<unsigned int>& headIx=headIndices ? *headIndices : animatedHeadIndices;
        auto& wings=wingVertices ? *wingVertices : animatedWings;
        auto& wingIx=wingIndices ? *wingIndices : animatedWingIndices;
        headV.clear();
        headIx.clear();
        for(int i=0;i<2;++i) { wings[i].clear(); wingIx[i].clear(); }

        glm::vec3 featherColour = glm::clamp(bodyColour * 0.78f, glm::vec3(0.0f), glm::vec3(1.0f));
        glm::vec3 wingColour = glm::clamp(bodyColour * 0.90f, glm::vec3(0.0f), glm::vec3(1.0f));
        glm::vec3 beakColour(1.0f, 0.48f, 0.04f);
        glm::vec3 eyeColour(0.025f, 0.018f, 0.012f);

        // A rounded breast and neck replace the old cube-based silhouette.
        const glm::vec3 torsoDimensions=baby ? glm::vec3(0.48f,0.40f,0.39f) : glm::vec3(0.57f,0.45f,0.42f);
        addEllipsoid(vertices, indices, glm::vec3(0.0f, 0.50f, 0.0f),torsoDimensions,bodyColour);
        // Overlapping feather scales catch light in small color changes across both flanks.
        // Keeping them close to the torso surface avoids the smooth, plastic silhouette.
        for(int row=0;row<4;++row)
        {
            const float y=-0.20f+row*0.13f;
            for(int column=0;column<5;++column)
            {
                const float x=-0.38f+column*0.17f+(row%2)*0.035f;
                const float nx=x/torsoDimensions.x,ny=y/torsoDimensions.y;
                const float nz=std::sqrt(std::max(0.12f,1.0f-nx*nx-ny*ny));
                for(float side:{-1.0f,1.0f})
                {
                    const float variation=0.86f+0.035f*((row*3+column)%5);
                    const glm::vec3 tint=glm::clamp(bodyColour*variation+glm::vec3(0.012f),glm::vec3(0.0f),glm::vec3(1.0f));
                    addEllipsoid(vertices,indices,{x,0.50f+y,side*(torsoDimensions.z*nz+0.012f)},
                                 {0.105f,0.071f,0.034f},tint,8,10,-0.20f);
                }
            }
        }
        addEllipsoid(vertices, indices, glm::vec3(0.25f, 0.60f, 0.0f),
                     baby ? glm::vec3(0.27f,0.30f,0.27f) : glm::vec3(0.34f,0.34f,0.33f),
                     glm::clamp(bodyColour * 1.12f, glm::vec3(0.0f), glm::vec3(1.0f)));
        const glm::vec3 headColour=duck
            ? glm::clamp(bodyColour*1.16f+glm::vec3(0.05f,0.04f,0.01f),glm::vec3(0.0f),glm::vec3(1.0f))
            : bodyColour;
        addEllipsoid(headV, headIx, glm::vec3(0.30f, baby ? 0.91f : 0.88f, 0.0f),
                     baby ? glm::vec3(0.35f,0.34f,0.30f) : glm::vec3(0.37f,0.29f,0.25f),headColour);
        if(!baby && !duck)
        {
            // Short overlapping nape feathers turn the adult skull into a tapered bird profile.
            for(int layer=0;layer<3;++layer)
                for(float side:{-1.0f,1.0f})
                    addEllipsoid(headV,headIx,{0.075f+layer*0.045f,0.82f-layer*0.035f,side*(0.12f-layer*0.012f)},
                                 {0.13f,0.045f,0.055f},featherColour*(0.94f+layer*0.025f),8,12,-0.22f);
        }

        // Rounded wings have small overlapping feather vanes along their edges.
        for (int sideIndex=0;sideIndex<2;++sideIndex)
        {
            const float side=sideIndex==0 ? -1.0f : 1.0f;
            addEllipsoid(wings[sideIndex],wingIx[sideIndex],{-0.03f,0.53f,side*0.34f},{0.34f,0.21f,0.12f},wingColour);
            for (int feather=0; feather<5; ++feather)
            {
                const float x=-0.31f+feather*0.13f;
                const float y=0.39f+feather*0.035f;
                const glm::vec3 tint=glm::clamp(wingColour*(0.88f+0.035f*feather),glm::vec3(0.0f),glm::vec3(1.0f));
                addEllipsoid(wings[sideIndex],wingIx[sideIndex],{x,y,side*0.435f},
                             {0.15f,0.065f,0.045f},tint,10,16,0.18f);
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
        if(!wingVertices || !wingIndices)
        {
            for(int side=0;side<2;++side)
            {
                const unsigned int base=static_cast<unsigned int>(vertices.size());
                vertices.insert(vertices.end(),wings[side].begin(),wings[side].end());
                for(unsigned int index:wingIx[side]) indices.push_back(base+index);
            }
        }
        // The head is a separate mesh so the neck can nod during every stride.
    }

    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour,
        std::vector<Vertex>* headVertices,
        std::vector<unsigned int>* headIndices,
        std::array<std::vector<Vertex>,2>* wingVertices,
        std::array<std::vector<unsigned int>,2>* wingIndices
    )
    {
        // The checked-in OBJ files are cuboid placeholders. Use the rounded,
        // feather-layered mesh until artist-authored character models are supplied.
        std::cout << "Using organic procedural character for: " << path << '\n';
        const bool isDuck=path.find("Duck")!=std::string::npos;
        const bool isBaby=path.find("Baby")!=std::string::npos;
        createChicken(vertices, indices, fallbackColour, isDuck, isBaby,
                      headVertices, headIndices, wingVertices, wingIndices);
        return true;
    }
}
