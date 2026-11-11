
#include "objects/Tree.h"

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

        vertices.push_back({a, color});
        vertices.push_back({b, color});
        vertices.push_back({c, color});

        indices.insert(indices.end(), {
            start, start + 1, start + 2
        });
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

        // Side canopy clusters create a fuller silhouette.
        addEllipsoid(
            vertices, indices,
            {-0.75f, 3.2f, 0.0f},
            {0.85f, 0.65f, 0.80f},
            leaf * 1.08f
        );

        addEllipsoid(
            vertices, indices,
            {0.75f, 3.25f, 0.1f},
            {0.85f, 0.70f, 0.80f},
            leaf * 0.88f
        );

        addEllipsoid(
            vertices, indices,
            {0.0f, 4.05f, 0.0f},
            {0.85f, 0.55f, 0.85f},
            leaf * 1.12f
        );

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
