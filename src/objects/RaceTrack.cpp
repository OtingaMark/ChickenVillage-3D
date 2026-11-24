
#include "objects/RaceTrack.h"

// Builds the oval from concentric elliptical rings and adds the checkered finish structure.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <vector>

namespace
{
    constexpr float PI = 3.14159265f;

    constexpr int TRACK_SEGMENTS = 180;

    constexpr float TRACK_CENTER_Z = -14.0f;

    constexpr float OUTER_RADIUS_X = 11.0f;
    constexpr float OUTER_RADIUS_Z = 6.0f;

    constexpr float INNER_RADIUS_X = 7.8f;
    constexpr float INNER_RADIUS_Z = 3.7f;

    // Add one triangle to the track mesh.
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

        indices.insert(
            indices.end(),
            {
                start,
                start + 1,
                start + 2
            }
        );
    }

    // Create a rectangular surface using two triangles.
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

    // Add a solid rectangular block.
    void addBox(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& minimum,
        const glm::vec3& maximum,
        const glm::vec3& color
    )
    {
        float x0 = minimum.x;
        float y0 = minimum.y;
        float z0 = minimum.z;

        float x1 = maximum.x;
        float y1 = maximum.y;
        float z1 = maximum.z;

        // Front face.
        addQuad(
            vertices, indices,
            {x0, y0, z1},
            {x1, y0, z1},
            {x1, y1, z1},
            {x0, y1, z1},
            color
        );

        // Back face.
        addQuad(
            vertices, indices,
            {x1, y0, z0},
            {x0, y0, z0},
            {x0, y1, z0},
            {x1, y1, z0},
            color
        );

        // Left face.
        addQuad(
            vertices, indices,
            {x0, y0, z0},
            {x0, y0, z1},
            {x0, y1, z1},
            {x0, y1, z0},
            color
        );

        // Right face.
        addQuad(
            vertices, indices,
            {x1, y0, z1},
            {x1, y0, z0},
            {x1, y1, z0},
            {x1, y1, z1},
            color
        );

        // Top face.
        addQuad(
            vertices, indices,
            {x0, y1, z1},
            {x1, y1, z1},
            {x1, y1, z0},
            {x0, y1, z0},
            color
        );

        // Bottom face.
        addQuad(
            vertices, indices,
            {x0, y0, z0},
            {x1, y0, z0},
            {x1, y0, z1},
            {x0, y0, z1},
            color
        );
    }

    // Calculate a point along the oval racing track.
    glm::vec3 trackPoint(
        float angle,
        float radiusX,
        float radiusZ,
        float height
    )
    {
        return {
            radiusX * std::cos(angle),
            height,
            TRACK_CENTER_Z + radiusZ * std::sin(angle)
        };
    }

    // Create the main dirt surface of the racing track.
    void addTrackSurface(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 dirt(0.40f, 0.24f, 0.12f);
        const glm::vec3 dirtAlternate(0.46f, 0.29f, 0.16f);
        const glm::vec3 dirtLight(0.50f, 0.32f, 0.18f);

        constexpr float height = -0.035f;

        for (int i = 0; i < TRACK_SEGMENTS; ++i)
        {
            float angle1 =
                2.0f * PI * i / TRACK_SEGMENTS;

            float angle2 =
                2.0f * PI * (i + 1) / TRACK_SEGMENTS;

            glm::vec3 outer1 = trackPoint(
                angle1,
                OUTER_RADIUS_X,
                OUTER_RADIUS_Z,
                height
            );

            glm::vec3 outer2 = trackPoint(
                angle2,
                OUTER_RADIUS_X,
                OUTER_RADIUS_Z,
                height
            );

            glm::vec3 inner1 = trackPoint(
                angle1,
                INNER_RADIUS_X,
                INNER_RADIUS_Z,
                height
            );

            glm::vec3 inner2 = trackPoint(
                angle2,
                INNER_RADIUS_X,
                INNER_RADIUS_Z,
                height
            );

            glm::vec3 color = dirt;

            if (i % 12 < 4)
                color = dirtAlternate;
            else if (i % 12 >= 8)
                color = dirtLight;

            addQuad(
                vertices,
                indices,
                outer1,
                outer2,
                inner2,
                inner1,
                color
            );
        }
    }

    // Add narrow strips around the edges of the track.
    void addTrackBorders(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 borderColor(0.83f, 0.73f, 0.52f);

        constexpr float height = -0.024f;
        constexpr float borderWidth = 0.16f;

        for (int i = 0; i < TRACK_SEGMENTS; ++i)
        {
            float a1 =
                2.0f * PI * i / TRACK_SEGMENTS;

            float a2 =
                2.0f * PI * (i + 1) / TRACK_SEGMENTS;

            // Outer edge.
            addQuad(
                vertices,
                indices,

                trackPoint(
                    a1,
                    OUTER_RADIUS_X,
                    OUTER_RADIUS_Z,
                    height
                ),

                trackPoint(
                    a2,
                    OUTER_RADIUS_X,
                    OUTER_RADIUS_Z,
                    height
                ),

                trackPoint(
                    a2,
                    OUTER_RADIUS_X - borderWidth,
                    OUTER_RADIUS_Z - borderWidth,
                    height
                ),

                trackPoint(
                    a1,
                    OUTER_RADIUS_X - borderWidth,
                    OUTER_RADIUS_Z - borderWidth,
                    height
                ),

                borderColor
            );

            // Inner edge.
            addQuad(
                vertices,
                indices,

                trackPoint(
                    a1,
                    INNER_RADIUS_X + borderWidth,
                    INNER_RADIUS_Z + borderWidth,
                    height
                ),

                trackPoint(
                    a2,
                    INNER_RADIUS_X + borderWidth,
                    INNER_RADIUS_Z + borderWidth,
                    height
                ),

                trackPoint(
                    a2,
                    INNER_RADIUS_X,
                    INNER_RADIUS_Z,
                    height
                ),

                trackPoint(
                    a1,
                    INNER_RADIUS_X,
                    INNER_RADIUS_Z,
                    height
                ),

                borderColor
            );
        }
    }

    // Add two visible lane separators around the oval.
    void addLaneSeparators(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 laneColor(0.78f, 0.63f, 0.40f);

        constexpr float lineWidth = 0.055f;
        constexpr float height = -0.017f;

        for (int lane = 1; lane <= 2; ++lane)
        {
            float fraction = lane / 3.0f;

            float radiusX =
                INNER_RADIUS_X +
                (OUTER_RADIUS_X - INNER_RADIUS_X) * fraction;

            float radiusZ =
                INNER_RADIUS_Z +
                (OUTER_RADIUS_Z - INNER_RADIUS_Z) * fraction;

            for (int i = 0; i < TRACK_SEGMENTS; ++i)
            {
                float a1 =
                    2.0f * PI * i / TRACK_SEGMENTS;

                float a2 =
                    2.0f * PI * (i + 1) / TRACK_SEGMENTS;

                addQuad(
                    vertices,
                    indices,

                    trackPoint(
                        a1,
                        radiusX - lineWidth,
                        radiusZ - lineWidth,
                        height
                    ),

                    trackPoint(
                        a2,
                        radiusX - lineWidth,
                        radiusZ - lineWidth,
                        height
                    ),

                    trackPoint(
                        a2,
                        radiusX + lineWidth,
                        radiusZ + lineWidth,
                        height
                    ),

                    trackPoint(
                        a1,
                        radiusX + lineWidth,
                        radiusZ + lineWidth,
                        height
                    ),

                    laneColor
                );
            }
        }
    }

    // Create the black-and-white finish line across all three lanes.
    void addFinishLine(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 white(0.95f, 0.93f, 0.85f);
        const glm::vec3 black(0.08f, 0.07f, 0.06f);

        constexpr int columns = 12;
        constexpr int rows = 2;

        float startX = INNER_RADIUS_X + 0.10f;
        float endX = OUTER_RADIUS_X - 0.10f;

        float startZ = TRACK_CENTER_Z - 0.32f;
        float endZ = TRACK_CENTER_Z + 0.32f;

        float tileWidth = (endX - startX) / columns;
        float tileDepth = (endZ - startZ) / rows;

        // Checkerboard tiles.
        for (int row = 0; row < rows; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                bool isWhite = (row + column) % 2 == 0;

                glm::vec3 color =
                    isWhite ? white : black;

                float x0 = startX + column * tileWidth;
                float x1 = x0 + tileWidth;

                float z0 = startZ + row * tileDepth;
                float z1 = z0 + tileDepth;

                addQuad(
                    vertices,
                    indices,
                    {x0, -0.012f, z0},
                    {x1, -0.012f, z0},
                    {x1, -0.012f, z1},
                    {x0, -0.012f, z1},
                    color
                );
            }
        }
    }

    // Build the wooden starting and finishing gate.
    void addStartFinishGate(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 darkWood(0.25f, 0.12f, 0.055f);
        const glm::vec3 wood(0.43f, 0.24f, 0.11f);

        // Two vertical support posts.
        addBox(
            vertices, indices,
            {7.35f, 0.0f, -14.12f},
            {7.62f, 3.35f, -13.88f},
            darkWood
        );

        addBox(
            vertices, indices,
            {11.20f, 0.0f, -14.12f},
            {11.47f, 3.35f, -13.88f},
            darkWood
        );

        // Main horizontal wooden beam.
        addBox(
            vertices, indices,
            {7.35f, 3.05f, -14.18f},
            {11.47f, 3.38f, -13.82f},
            wood
        );

        // Checkered banner hanging beneath the beam.
        const glm::vec3 white(0.94f, 0.92f, 0.83f);
        const glm::vec3 black(0.08f, 0.07f, 0.06f);

        constexpr int columns = 10;
        constexpr int rows = 2;

        float bannerWidth = 3.52f / columns;
        float bannerHeight = 0.65f / rows;

        for (int row = 0; row < rows; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                glm::vec3 color =
                    (row + column) % 2 == 0
                    ? white
                    : black;

                float x0 = 7.65f + column * bannerWidth;
                float x1 = x0 + bannerWidth;

                float y0 = 2.35f + row * bannerHeight;
                float y1 = y0 + bannerHeight;

                addBox(
                    vertices, indices,
                    {x0, y0, -14.16f},
                    {x1, y1, -13.84f},
                    color
                );
            }
        }
    }

    // Add wooden spectator benches outside the oval track.
    void addSpectatorArea(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 supportWood(0.27f, 0.13f, 0.055f);
        const glm::vec3 benchWood(0.48f, 0.27f, 0.12f);
        const glm::vec3 benchLight(0.58f, 0.35f, 0.17f);

        // Three rows of raised benches.
        for (int row = 0; row < 3; ++row)
        {
            float z = -21.8f - row * 0.85f;
            float height = 0.35f + row * 0.32f;

            // Vertical supports.
            for (int side = -1; side <= 1; ++side)
            {
                float x = side * 2.6f;

                addBox(
                    vertices, indices,
                    {x - 0.10f, 0.0f, z - 0.10f},
                    {x + 0.10f, height + 0.20f, z + 0.10f},
                    supportWood
                );
            }

            // Main seating surface.
            addBox(
                vertices, indices,
                {-2.8f, height, z - 0.22f},
                {2.8f, height + 0.20f, z + 0.22f},
                row % 2 == 0 ? benchWood : benchLight
            );

            // Front support beam.
            addBox(
                vertices, indices,
                {-2.8f, height - 0.12f, z + 0.12f},
                {2.8f, height + 0.02f, z + 0.25f},
                supportWood
            );
        }

        // Small wooden spectator-area boundary posts.
        for (int side : {-1, 1})
        {
            float x = side * 3.2f;

            addBox(
                vertices, indices,
                {x - 0.08f, 0.0f, -21.5f},
                {x + 0.08f, 1.5f, -24.5f},
                supportWood
            );
        }
    }

    // Add a few simple race obstacles and visual props near the lane.
    void addRaceProps(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices
    )
    {
        const glm::vec3 barrel(0.44f, 0.24f, 0.12f);
        const glm::vec3 marker(0.84f, 0.78f, 0.25f);

        const glm::vec3 positions[] = {
            {-5.0f, 0.0f, -13.5f},
            {0.0f, 0.0f, -16.0f},
            {5.0f, 0.0f, -13.5f}
        };

        for (const glm::vec3& pos : positions)
        {
            addBox(
                vertices, indices,
                {pos.x - 0.26f, -0.04f, pos.z - 0.26f},
                {pos.x + 0.26f, 0.45f, pos.z + 0.26f},
                barrel
            );

            addBox(
                vertices, indices,
                {pos.x - 0.05f, 0.38f, pos.z - 0.05f},
                {pos.x + 0.05f, 0.80f, pos.z + 0.05f},
                marker
            );
        }

        // A small bundle of straw markers by the finish gate.
        addBox(
            vertices, indices,
            {7.05f, 0.0f, -12.3f},
            {7.50f, 0.55f, -11.9f},
            {0.76f, 0.63f, 0.29f}
        );

        addBox(
            vertices, indices,
            {10.95f, 0.0f, -12.3f},
            {11.40f, 0.55f, -11.9f},
            {0.76f, 0.63f, 0.29f}
        );
    }

    // Assemble the complete racing track into one mesh.
    Mesh createTrack()
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        addTrackSurface(vertices, indices);
        addTrackBorders(vertices, indices);
        addLaneSeparators(vertices, indices);
        addFinishLine(vertices, indices);
        addStartFinishGate(vertices, indices);
        addRaceProps(vertices, indices);
        addSpectatorArea(vertices, indices);

        return Mesh(vertices, indices);
    }
}

// Construct the racing track and its additional structures.
RaceTrack::RaceTrack()
    : mesh(createTrack())
{
}

// Draw the complete racing environment.
void RaceTrack::draw(GLuint shaderProgram) const
{
    glm::mat4 model(1.0f);

    GLint modelLocation =
        glGetUniformLocation(shaderProgram, "model");

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    mesh.draw();
}
