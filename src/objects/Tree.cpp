
#include "objects/Tree.h"

// Creates the trunk and faceted leaf clusters as one reusable static mesh.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>

namespace
{
    constexpr float PI = 3.14159265f;

    void addTriangle(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& color
    )
    {
        unsigned int start =
            static_cast<unsigned int>(vertices.size());

        const glm::vec3 normal=glm::normalize(glm::cross(b-a,c-a));
        vertices.push_back({a, color, normal});
        vertices.push_back({b, color, normal});
        vertices.push_back({c, color, normal});

        indices.insert(indices.end(), {
            start, start + 1, start + 2
        });
    }

    // Add a pointed, folded leaf as a small four-triangle mesh.
    void addLeaf(std::vector<Vertex>& vertices,std::vector<unsigned int>& indices,
                 const glm::vec3& base,float angle,float length,float width,
                 float lift,const glm::vec3& color)
    {
        const glm::vec3 direction(std::cos(angle),lift,std::sin(angle));
        const glm::vec3 tip=base+direction*length;
        const glm::vec3 side(-std::sin(angle)*width,0.0f,std::cos(angle)*width);
        const glm::vec3 ridge=(base+tip)*0.5f+glm::vec3(0.0f,width*0.55f,0.0f);
        addTriangle(vertices,indices,base,ridge,base+side,color);
        addTriangle(vertices,indices,base+side,ridge,tip,color*1.12f);
        addTriangle(vertices,indices,base,base-side,ridge,color*0.82f);
        addTriangle(vertices,indices,base-side,tip,ridge,color);
    }

    // Scatter individual leaf shapes over each rounded canopy clump.
    void addLeafCover(std::vector<Vertex>& vertices,std::vector<unsigned int>& indices,
                      const glm::vec3& center,const glm::vec3& radii,int count,
                      const glm::vec3& baseColor,int seed)
    {
        for(int i=0;i<count;++i)
        {
            const float a=static_cast<float>(seed+i*17);
            const auto rand01=[](float value)
            {
                const float n=std::sin(value*12.9898f)*43758.5453f;
                return n-std::floor(n);
            };
            const float vertical=2.0f*rand01(a)-1.0f;
            const float around=2.0f*PI*rand01(a+4.7f);
            const float horizontal=std::sqrt(1.0f-vertical*vertical);
            const glm::vec3 point=center+1.025f*glm::vec3(
                horizontal*std::cos(around)*radii.x,
                vertical*radii.y,
                horizontal*std::sin(around)*radii.z);
            const float tone=0.72f+rand01(a+3.2f)*0.50f;
            addLeaf(vertices,indices,point,rand01(a+5.4f)*2.0f*PI,
                    0.18f+rand01(a+6.1f)*0.16f,0.065f+rand01(a+8.2f)*0.035f,
                    -0.20f+rand01(a+2.2f)*0.50f,
                    glm::clamp(baseColor*tone,glm::vec3(0.0f),glm::vec3(1.0f)));
        }
    }

    void addQuad(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& color
    )
    {
        addTriangle(vertices, indices, a, b, c, color);
        addTriangle(vertices, indices, a, c, d, color);
    }

    // Creates a vertical tapered tree trunk.
    void addCylinder(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        float bottomRadius,
        float topRadius,
        float height,
        const glm::vec3& color
    )
    {
        constexpr int sides = 12;

        for (int i = 0; i < sides; ++i)
        {
            float a1 = 2.0f * PI * i / sides;
            float a2 = 2.0f * PI * (i + 1) / sides;

            glm::vec3 b1(
                std::cos(a1) * bottomRadius, 0,
                std::sin(a1) * bottomRadius
            );

            glm::vec3 b2(
                std::cos(a2) * bottomRadius, 0,
                std::sin(a2) * bottomRadius
            );

            glm::vec3 t1(
                std::cos(a1) * topRadius, height,
                std::sin(a1) * topRadius
            );

            glm::vec3 t2(
                std::cos(a2) * topRadius, height,
                std::sin(a2) * topRadius
            );

            addQuad(
                vertices, indices,
                b1, b2, t2, t1, color
            );
        }
    }

    // Creates an ellipsoid for the tree canopy.
    void addEllipsoid(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        const glm::vec3& radii,
        const glm::vec3& color
    )
    {
        constexpr int slices = 16;
        constexpr int stacks = 10;

        for (int stack = 0; stack < stacks; ++stack)
        {
            float phi1 = -PI / 2.0f + PI * stack / stacks;
            float phi2 = -PI / 2.0f + PI * (stack + 1) / stacks;

            for (int slice = 0; slice < slices; ++slice)
            {
                float theta1 = 2.0f * PI * slice / slices;
                float theta2 = 2.0f * PI * (slice + 1) / slices;

                auto point = [&](float phi, float theta)
                {
                    return center + glm::vec3(
                        radii.x * std::cos(phi) * std::cos(theta),
                        radii.y * std::sin(phi),
                        radii.z * std::cos(phi) * std::sin(theta)
                    );
                };

                glm::vec3 a = point(phi1, theta1);
                glm::vec3 b = point(phi1, theta2);
                glm::vec3 c = point(phi2, theta2);
                glm::vec3 d = point(phi2, theta1);

                addTriangle(vertices, indices, a, b, c, color);
                addTriangle(vertices, indices, a, c, d, color);
            }
        }
    }

    Mesh createTreeMesh(int variation)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        const glm::vec3 bark(0.25f, 0.12f, 0.055f);
        const glm::vec3 barkLight(0.34f, 0.17f, 0.075f);

        // Main trunk.
        addCylinder(
            vertices, indices,
            0.25f, 0.15f, 2.8f, bark
        );

        // Branches.
        addCylinder(
            vertices, indices,
            0.12f, 0.055f, 1.25f, barkLight
        );

        // Layered foliage colours.
        const glm::vec3 leafColors[] = {
            {0.10f, 0.34f, 0.10f},
            {0.15f, 0.40f, 0.12f},
            {0.21f, 0.43f, 0.13f},
            {0.12f, 0.31f, 0.09f}
        };

        int colorIndex = variation % 4;
        if (colorIndex < 0)
            colorIndex += 4;

        glm::vec3 leaf = leafColors[colorIndex];

        // Main canopy.
        addEllipsoid(
            vertices, indices,
            {0.0f, 3.5f, 0.0f},
            {1.25f, 0.85f, 1.15f},
            leaf
        );
        addLeafCover(vertices,indices,{0.0f,3.5f,0.0f},{1.25f,0.85f,1.15f},64,leaf,variation*131+11);

        // Side canopy clusters create a fuller silhouette.
        addEllipsoid(
            vertices, indices,
            {-0.75f, 3.2f, 0.0f},
            {0.85f, 0.65f, 0.80f},
            leaf * 1.08f
        );
        addLeafCover(vertices,indices,{-0.75f,3.2f,0.0f},{0.85f,0.65f,0.80f},38,leaf*1.08f,variation*137+23);

        addEllipsoid(
            vertices, indices,
            {0.75f, 3.25f, 0.1f},
            {0.85f, 0.70f, 0.80f},
            leaf * 0.88f
        );
        addLeafCover(vertices,indices,{0.75f,3.25f,0.1f},{0.85f,0.70f,0.80f},38,leaf*0.88f,variation*149+37);

        addEllipsoid(
            vertices, indices,
            {0.0f, 4.05f, 0.0f},
            {0.85f, 0.55f, 0.85f},
            leaf * 1.12f
        );
        addLeafCover(vertices,indices,{0.0f,4.05f,0.0f},{0.85f,0.55f,0.85f},40,leaf*1.12f,variation*157+41);

        return Mesh(vertices, indices);
    }
}

Tree::Tree(
    const glm::vec3& position,
    float scale,
    int variation
)
    : mesh(createTreeMesh(variation)),
      position(position),
      scale(scale)
{
}

void Tree::draw(GLuint shaderProgram) const
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, position);
    model = glm::scale(model, glm::vec3(scale));

    GLint location =
        glGetUniformLocation(shaderProgram, "model");

    glUniformMatrix4fv(
        location,
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    mesh.draw();
}
