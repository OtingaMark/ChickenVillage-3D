
#include "objects/Environment.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <vector>

namespace
{
    constexpr float GROUND_SIZE = 35.0f;
    constexpr int GROUND_SEGMENTS = 56;
    constexpr float GROUND_HEIGHT = -0.055f;

    // Add a triangle to the environment mesh.
    void triangle(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& color
    )
    {
        const unsigned int start =
            static_cast<unsigned int>(vertices.size());

        vertices.push_back({a, color});
        vertices.push_back({b, color});
        vertices.push_back({c, color});

        indices.insert(
            indices.end(),
            {start, start + 1, start + 2}
        );
    }

    // Add a rectangular surface using two triangles.
    void quad(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& color
    )
    {
        triangle(vertices, indices, a, b, c, color);
        triangle(vertices, indices, a, c, d, color);
    }

    // Add a solid rectangular wooden block.
    void box(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& minimum,
        const glm::vec3& maximum,
        const glm::vec3& color
    )
    {
        const float x0 = minimum.x;
        const float y0 = minimum.y;
        const float z0 = minimum.z;

        const float x1 = maximum.x;
        const float y1 = maximum.y;
        const float z1 = maximum.z;

        // Front face.
        quad(
            vertices, indices,
            {x0, y0, z1},
            {x1, y0, z1},
            {x1, y1, z1},
            {x0, y1, z1},
            color
        );

        // Back face.
        quad(
            vertices, indices,
            {x1, y0, z0},
            {x0, y0, z0},
            {x0, y1, z0},
            {x1, y1, z0},
            color
        );

        // Left face.
        quad(
            vertices, indices,
            {x0, y0, z0},
            {x0, y0, z1},
            {x0, y1, z1},
            {x0, y1, z0},
            color
        );

        // Right face.
        quad(
            vertices, indices,
            {x1, y0, z1},
            {x1, y0, z0},
            {x1, y1, z0},
            {x1, y1, z1},
            color
        );

        // Top face.
        quad(
            vertices, indices,
            {x0, y1, z1},
            {x1, y1, z1},
            {x1, y1, z0},
            {x0, y1, z0},
            color
        );

        // Bottom face.
        quad(
            vertices, indices,
            {x0, y0, z0},
            {x1, y0, z0},
            {x1, y0, z1},
            {x0, y0, z1},
            color
        );
    }

    // Calculate a smoothly varying grass colour at a given position.
    glm::vec3 grassColor(float x, float z)
    {
        // Combine gentle waves to avoid obvious geometric patterns.
        const float variation =
            0.012f * std::sin(x * 0.22f + z * 0.13f) *
                     std::cos(z * 0.18f - x * 0.09f)
            + 0.006f * std::sin(x * 0.48f + z * 0.31f);

        return glm::vec3(
            0.20f + variation,
            0.40f + variation,
            0.16f + variation * 0.65f
        );
    }

    // Create the large grass terrain.
    // Shared vertices allow neighbouring sections to blend smoothly.
    void addTerrain(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const float cellSize =
            (GROUND_SIZE * 2.0f) / GROUND_SEGMENTS;

        // Generate the terrain vertices.
        for (int x = 0; x <= GROUND_SEGMENTS; ++x)
        {
            for (int z = 0; z <= GROUND_SEGMENTS; ++z)
            {
                const float worldX =
                    -GROUND_SIZE + x * cellSize;

                const float worldZ =
                    -GROUND_SIZE + z * cellSize;

                vertices.push_back({
                    glm::vec3(
                        worldX,
                        GROUND_HEIGHT,
                        worldZ
                    ),
                    grassColor(worldX, worldZ)
                });
            }
        }

        // Connect the vertices to form the terrain surface.
        const unsigned int rowSize =
            static_cast<unsigned int>(GROUND_SEGMENTS + 1);

        for (int x = 0; x < GROUND_SEGMENTS; ++x)
        {
            for (int z = 0; z < GROUND_SEGMENTS; ++z)
            {
                const unsigned int topLeft =
                    static_cast<unsigned int>(x) * rowSize + z;

                const unsigned int topRight =
                    topLeft + 1;

                const unsigned int bottomLeft =
                    topLeft + rowSize;

                const unsigned int bottomRight =
                    bottomLeft + 1;

                // First triangle.
                indices.push_back(topLeft);
                indices.push_back(topRight);
                indices.push_back(bottomRight);

                // Second triangle.
                indices.push_back(topLeft);
                indices.push_back(bottomRight);
                indices.push_back(bottomLeft);
            }
        }
    }

    // Build the wooden fence around the farmhouse yard.
    void addFarmFence(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 wood(0.30f, 0.16f, 0.075f);
        const glm::vec3 post(0.24f, 0.12f, 0.055f);

        // Back fence posts.
        for (int i = 0; i <= 8; ++i)
        {
            const float x = -6.0f + i * 1.5f;

            box(
                vertices, indices,
                {x - 0.07f, 0.0f, -5.0f},
                {x + 0.07f, 1.25f, -4.86f},
                post
            );
        }

        // Back fence rails.
        box(
            vertices, indices,
            {-6.0f, 0.72f, -5.0f},
            {6.0f, 0.88f, -4.86f},
            wood
        );

        box(
            vertices, indices,
            {-6.0f, 0.30f, -5.0f},
            {6.0f, 0.44f, -4.86f},
            wood
        );

        // Side fences.
        for (int side : {-1, 1})
        {
            const float x = side * 6.0f;

            for (int i = 0; i <= 4; ++i)
            {
                const float z = -5.0f + i * 1.45f;

                box(
                    vertices, indices,
                    {x - 0.07f, 0.0f, z - 0.07f},
                    {x + 0.07f, 1.25f, z + 0.07f},
                    post
                );
            }

            box(
                vertices, indices,
                {x - 0.07f, 0.72f, -5.0f},
                {x + 0.07f, 0.88f, 0.8f},
                wood
            );

            box(
                vertices, indices,
                {x - 0.07f, 0.30f, -5.0f},
                {x + 0.07f, 0.44f, 0.8f},
                wood
            );
        }
    }

    // Add decorative shrubs around the farmhouse.
    void addShrubs(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 shrubDark(0.10f, 0.30f, 0.10f);
        const glm::vec3 shrubLight(0.16f, 0.39f, 0.12f);

        const glm::vec3 shrubPositions[][2] = {
            {{-4.8f, 0.0f, 2.4f}, {-4.0f, 0.0f, 2.5f}},
            {{ 4.5f, 0.0f, 2.6f}, { 5.2f, 0.0f, 2.4f}},
            {{-4.7f, 0.0f, -2.4f}, {-3.9f, 0.0f, -2.6f}},
            {{ 4.2f, 0.0f, -2.7f}, { 5.0f, 0.0f, -2.5f}}
        };

        for (const auto& pair : shrubPositions)
        {
            for (const glm::vec3& position : pair)
            {
                const glm::vec3 tip(
                    position.x,
                    0.78f,
                    position.z
                );

                triangle(
                    vertices, indices,
                    {position.x - 0.42f, 0.02f, position.z},
                    {position.x + 0.42f, 0.02f, position.z},
                    tip,
                    shrubDark
                );

                triangle(
                    vertices, indices,
                    {position.x, 0.02f, position.z - 0.42f},
                    {position.x, 0.02f, position.z + 0.42f},
                    tip,
                    shrubLight
                );
            }
        }
    }

    // Add small grass tufts throughout the farmhouse yard.
    void addGrassTufts(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 grassDark(0.12f, 0.34f, 0.10f);
        const glm::vec3 grassLight(0.30f, 0.53f, 0.18f);

        for (int i = 0; i < 70; ++i)
        {
            const float x =
                -12.0f + static_cast<float>((i * 37) % 240) / 10.0f;

            const float z =
                -4.0f + static_cast<float>((i * 23) % 145) / 10.0f;

            // Keep the access road clear.
            if (x > -2.2f && x < 2.2f &&
                z > 1.0f && z < 10.5f)
            {
                continue;
            }

            // Keep the immediate farmhouse area uncluttered.
            if (x > -2.5f && x < 2.5f &&
                z > -2.0f && z < 2.0f)
            {
                continue;
            }

            const float height =
                0.18f + 0.07f * (i % 4);

            const float width =
                0.07f + 0.025f * (i % 3);

            const glm::vec3 base(
                x,
                GROUND_HEIGHT + 0.005f,
                z
            );

            // First blade of grass.
            triangle(
                vertices, indices,
                base + glm::vec3(-width, 0.0f, 0.0f),
                base + glm::vec3(width, 0.0f, 0.0f),
                base + glm::vec3(0.0f, height, 0.0f),
                grassDark
            );

            // Second blade of grass.
            triangle(
                vertices, indices,
                base + glm::vec3(0.0f, 0.0f, -width),
                base + glm::vec3(0.0f, 0.0f, width),
                base + glm::vec3(0.0f, height * 0.85f, 0.0f),
                grassLight
            );
        }
    }

    // Assemble the complete environment geometry.
    Mesh makeEnvironment()
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        addTerrain(vertices, indices);
        addFarmFence(vertices, indices);
        addShrubs(vertices, indices);
        addGrassTufts(vertices, indices);

        return Mesh(vertices, indices);
    }
}

// Construct the village environment.
Environment::Environment()
    : mesh(makeEnvironment())
{
}

// Draw the environment.
void Environment::draw(GLuint shaderProgram) const
{
    const glm::mat4 model(1.0f);

    const GLint location =
        glGetUniformLocation(shaderProgram, "model");

    glUniformMatrix4fv(
        location,
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    mesh.draw();
}
