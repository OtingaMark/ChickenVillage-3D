
#include "objects/Environment.h"

// Generates the village ground cover, flowers and grass tufts in a shared static mesh.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <utility>
#include <vector>

namespace
{
    constexpr float PI = 3.14159265f;
    constexpr float GROUND_Y = -0.055f;

    // ============================================================
    // BASIC GEOMETRY HELPERS
    // ============================================================

    void triangle(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& color)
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

    void quad(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& color)
    {
        triangle(vertices, indices, a, b, c, color);
        triangle(vertices, indices, a, c, d, color);
    }

    void box(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& low,
        const glm::vec3& high,
        const glm::vec3& color)
    {
        const float x0 = low.x;
        const float y0 = low.y;
        const float z0 = low.z;

        const float x1 = high.x;
        const float y1 = high.y;
        const float z1 = high.z;

        quad(vertices, indices,
             {x0, y0, z1}, {x1, y0, z1},
             {x1, y1, z1}, {x0, y1, z1}, color);

        quad(vertices, indices,
             {x1, y0, z0}, {x0, y0, z0},
             {x0, y1, z0}, {x1, y1, z0}, color);

        quad(vertices, indices,
             {x0, y0, z0}, {x0, y0, z1},
             {x0, y1, z1}, {x0, y1, z0}, color);

        quad(vertices, indices,
             {x1, y0, z1}, {x1, y0, z0},
             {x1, y1, z0}, {x1, y1, z1}, color);

        quad(vertices, indices,
             {x0, y1, z1}, {x1, y1, z1},
             {x1, y1, z0}, {x0, y1, z0}, color);

        quad(vertices, indices,
             {x0, y0, z0}, {x1, y0, z0},
             {x1, y0, z1}, {x0, y0, z1}, color);
    }

    float randomValue(int seed)
    {
        const float value =
            std::sin(static_cast<float>(seed) * 127.1f)
            * 43758.5453f;

        return value - std::floor(value);
    }

    // ============================================================
    // OBJECT PLACEMENT
    // ============================================================

    bool isReservedArea(float x, float z)
    {
        // Keep the farmhouse and its yard clear.
        if (x > -7.5f && x < 7.5f &&
            z > -6.5f && z < 6.5f)
        {
            return true;
        }

        // Keep the farmhouse approach path clear.
        if (std::abs(x) < 3.0f &&
            z > 3.0f && z < 12.0f)
        {
            return true;
        }

        // Keep the complete race track area clear.
        if (x > -13.5f && x < 13.5f &&
            z > -22.5f && z < -6.5f)
        {
            return true;
        }

        return false;
    }

    // ============================================================
    // GRASS SYSTEM
    // ============================================================

    void addGrassBlade(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& base,
        float height,
        float width,
        float direction,
        const glm::vec3& color)
    {
        const glm::vec3 side(
            std::cos(direction) * width,
            0.0f,
            std::sin(direction) * width
        );

        const glm::vec3 tip(
            base.x + std::cos(direction + 0.6f) * width * 0.6f,
            base.y + height,
            base.z + std::sin(direction + 0.6f) * width * 0.6f
        );

        triangle(
            vertices,
            indices,
            base - side,
            base + side,
            tip,
            color
        );
    }

    void addGrassTuft(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        float x,
        float z,
        float height,
        float width,
        int seed)
    {
        const glm::vec3 base(
            x,
            GROUND_Y + 0.012f,
            z
        );

        const glm::vec3 colors[] = {
            {0.11f, 0.31f, 0.08f},
            {0.17f, 0.38f, 0.10f},
            {0.25f, 0.45f, 0.13f},
            {0.29f, 0.48f, 0.16f}
        };

        for (int i = 0; i < 4; ++i)
        {
            const float direction =
                i * (PI / 2.0f) +
                randomValue(seed + i) * 0.5f;

            const float bladeHeight =
                height * (0.65f + randomValue(seed + i * 7) * 0.55f);

            addGrassBlade(
                vertices,
                indices,
                base,
                bladeHeight,
                width,
                direction,
                colors[(seed + i) % 4]
            );
        }
    }

    void addGrassField(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices)
    {
        // Grass is generated in scattered clusters.
        // This avoids the dotted grid appearance.

        int seed = 700;

        // More, slightly taller tufts make blades visible around the paths and yard.
        for (int cluster = 0; cluster < 280; ++cluster)
        {
            const float centerX =
                -30.0f + randomValue(seed++) * 60.0f;

            const float centerZ =
                -30.0f + randomValue(seed++) * 60.0f;

            if (isReservedArea(centerX, centerZ))
                continue;

            const int tuftCount =
                4 + static_cast<int>(randomValue(seed++) * 6.0f);

            for (int tuft = 0; tuft < tuftCount; ++tuft)
            {
                const float angle =
                    randomValue(seed++) * 2.0f * PI;

                const float distance =
                    randomValue(seed++) * 0.85f;

                const float x =
                    centerX + std::cos(angle) * distance;

                const float z =
                    centerZ + std::sin(angle) * distance;

                if (isReservedArea(x, z))
                    continue;

                const float height =
                    0.22f + randomValue(seed++) * 0.30f;

                const float width =
                    0.050f + randomValue(seed++) * 0.040f;

                addGrassTuft(
                    vertices,
                    indices,
                    x,
                    z,
                    height,
                    width,
                    seed
                );
            }
        }
    }

    // ============================================================
    // BUSHES AND SHRUBS
    // ============================================================

    void addBush(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& position,
        const glm::vec3& scale,
        int variation)
    {
        constexpr int rings = 6;
        constexpr int segments = 10;

        const glm::vec3 greenColors[] = {
            {0.07f, 0.26f, 0.07f},
            {0.09f, 0.32f, 0.08f},
            {0.12f, 0.37f, 0.10f},
            {0.17f, 0.43f, 0.13f},
            {0.20f, 0.46f, 0.15f}
        };

        const glm::vec3 baseColor =
            greenColors[variation % 5];

        std::vector<glm::vec3> points;

        for (int ring = 0; ring <= rings; ++ring)
        {
            const float v =
                static_cast<float>(ring) / rings;

            const float latitude =
                -PI * 0.5f + v * PI;

            const float ringRadius =
                std::cos(latitude);

            for (int segment = 0; segment <= segments; ++segment)
            {
                const float angle =
                    2.0f * PI * segment / segments;

                const float irregularity =
                    0.93f + 0.07f *
                    std::sin(angle * 3.0f + variation);

                points.emplace_back(
                    position.x +
                        std::cos(angle) * ringRadius *
                        scale.x * irregularity,

                    position.y +
                        std::sin(latitude) * scale.y,

                    position.z +
                        std::sin(angle) * ringRadius *
                        scale.z * irregularity
                );
            }
        }

        for (int ring = 0; ring < rings; ++ring)
        {
            for (int segment = 0; segment < segments; ++segment)
            {
                const int row = segments + 1;

                const unsigned int a =
                    ring * row + segment;

                const unsigned int b = a + 1;
                const unsigned int c = a + row;
                const unsigned int d = c + 1;

                const float shade =
                    0.88f + 0.15f *
                    randomValue(ring * 71 + segment * 19 + variation);

                const glm::vec3 color =
                    baseColor * shade;

                triangle(
                    vertices, indices,
                    points[a], points[c], points[b],
                    color
                );

                triangle(
                    vertices, indices,
                    points[b], points[c], points[d],
                    color
                );
            }
        }
    }

    void addBushCluster(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        int variation)
    {
        // Large central bush.
        addBush(
            vertices, indices,
            center + glm::vec3(0.0f, 0.0f, 0.0f),
            {0.75f, 0.62f, 0.70f},
            variation
        );

        // Smaller bush on the left.
        addBush(
            vertices, indices,
            center + glm::vec3(-0.65f, -0.06f, 0.18f),
            {0.48f, 0.43f, 0.46f},
            variation + 1
        );

        // Smaller bush on the right.
        addBush(
            vertices, indices,
            center + glm::vec3(0.60f, -0.08f, 0.20f),
            {0.45f, 0.40f, 0.48f},
            variation + 2
        );

        // A smaller rear shrub adds depth.
        addBush(
            vertices, indices,
            center + glm::vec3(0.05f, 0.12f, -0.55f),
            {0.42f, 0.43f, 0.42f},
            variation + 3
        );
    }

    // ============================================================
    // FLOWERS
    // ============================================================

    void addFlower(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        float x,
        float z,
        int variation)
    {
        const float height =
            0.42f + randomValue(variation + 17) * 0.22f;

        const glm::vec3 base(
            x,
            GROUND_Y + 0.015f,
            z
        );

        const glm::vec3 top =
            base + glm::vec3(0.0f, height, 0.0f);

        const glm::vec3 stemColor(0.10f, 0.34f, 0.08f);

        // Main stem.
        triangle(
            vertices, indices,
            base + glm::vec3(-0.018f, 0.0f, 0.0f),
            base + glm::vec3(0.018f, 0.0f, 0.0f),
            top,
            stemColor
        );

        // Side leaf.
        triangle(
            vertices, indices,
            base + glm::vec3(0.0f, height * 0.30f, 0.0f),
            base + glm::vec3(0.19f, height * 0.44f, 0.0f),
            base + glm::vec3(0.02f, height * 0.57f, 0.04f),
            {0.13f, 0.42f, 0.09f}
        );

        const glm::vec3 flowerColors[] = {
            {0.98f, 0.20f, 0.42f},
            {1.00f, 0.76f, 0.12f},
            {0.75f, 0.30f, 0.95f},
            {0.97f, 0.91f, 0.76f},
            {0.98f, 0.39f, 0.12f}
        };

        const glm::vec3 petalColor =
            flowerColors[variation % 5];

        const float radius = 0.105f;
        const float centerY = top.y;

        // Five visible petals arranged around the centre.
        for (int i = 0; i < 5; ++i)
        {
            const float angle =
                2.0f * PI * i / 5.0f;

            const float nextAngle =
                angle + 0.75f;

            const glm::vec3 petalA(
                x + std::cos(angle) * radius,
                centerY,
                z + std::sin(angle) * radius
            );

            const glm::vec3 petalB(
                x + std::cos(nextAngle) * radius,
                centerY,
                z + std::sin(nextAngle) * radius
            );

            triangle(
                vertices, indices,
                top,
                petalA,
                petalB,
                petalColor
            );
        }

        // Flower centre.
        const float centreRadius = 0.035f;

        triangle(
            vertices, indices,
            top + glm::vec3(-centreRadius, 0.012f, 0.0f),
            top + glm::vec3(centreRadius, 0.012f, 0.0f),
            top + glm::vec3(0.0f, 0.045f, centreRadius),
            {1.0f, 0.78f, 0.12f}
        );
    }

    void addFlowerPatch(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        int count,
        int seed)
    {
        for (int i = 0; i < count; ++i)
        {
            const float angle =
                randomValue(seed + i * 13) * 2.0f * PI;

            const float distance =
                0.25f + randomValue(seed + i * 29) * 1.7f;

            const float x =
                center.x + std::cos(angle) * distance;

            const float z =
                center.z + std::sin(angle) * distance;

            if (isReservedArea(x, z))
                continue;

            addFlower(
                vertices,
                indices,
                x,
                z,
                seed + i
            );
        }
    }

    // ============================================================
    // ROCKS
    // ============================================================

    void addRock(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& position,
        float size,
        int seed)
    {
        constexpr int segments = 8;

        const glm::vec3 rockColors[] = {
            {0.34f, 0.33f, 0.30f},
            {0.42f, 0.41f, 0.38f},
            {0.49f, 0.47f, 0.43f},
            {0.31f, 0.32f, 0.30f},
            {0.45f, 0.43f, 0.40f}
        };

        const glm::vec3 baseColor =
            rockColors[seed % 5];

        const float height =
            size * (0.48f + randomValue(seed + 9) * 0.35f);

        glm::vec3 bottom[segments];
        glm::vec3 top[segments];

        for (int i = 0; i < segments; ++i)
        {
            const float angle =
                2.0f * PI * i / segments;

            const float irregularity =
                0.72f + randomValue(seed + i * 11) * 0.48f;

            const float radius =
                size * irregularity;

            bottom[i] = glm::vec3(
                position.x + std::cos(angle) * radius,
                GROUND_Y + 0.012f,
                position.z + std::sin(angle) * radius
            );

            top[i] = glm::vec3(
                position.x + std::cos(angle) * radius * 0.72f,
                GROUND_Y + height *
                    (0.76f + randomValue(seed + i * 17) * 0.24f),
                position.z + std::sin(angle) * radius * 0.72f
            );
        }

        const glm::vec3 topCenter(
            position.x,
            GROUND_Y + height,
            position.z
        );

        for (int i = 0; i < segments; ++i)
        {
            const int next = (i + 1) % segments;

            const float shade =
                0.80f + randomValue(seed + i * 23) * 0.35f;

            const glm::vec3 color =
                baseColor * shade;

            // Sloping rock surface.
            quad(
                vertices, indices,
                bottom[i],
                bottom[next],
                top[next],
                top[i],
                color
            );

            // Faceted upper surface.
            triangle(
                vertices, indices,
                top[i],
                top[next],
                topCenter,
                color * 1.08f
            );
        }
    }

    void addRockCluster(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        int seed)
    {
        // Main boulder.
        addRock(
            vertices, indices,
            center,
            0.58f,
            seed
        );

        // Medium stone.
        addRock(
            vertices, indices,
            center + glm::vec3(0.65f, 0.0f, 0.18f),
            0.36f,
            seed + 1
        );

        // Smaller stone.
        addRock(
            vertices, indices,
            center + glm::vec3(-0.48f, 0.0f, 0.32f),
            0.25f,
            seed + 2
        );

        // Small scattered stone.
        addRock(
            vertices, indices,
            center + glm::vec3(0.35f, 0.0f, -0.48f),
            0.18f,
            seed + 3
        );
    }

    // ============================================================
    // FARMHOUSE FENCE
    // ============================================================

    void addFence(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices)
    {
        const glm::vec3 wood(0.30f, 0.16f, 0.075f);
        const glm::vec3 post(0.24f, 0.12f, 0.055f);

        for (int i = 0; i <= 8; ++i)
        {
            const float x = -6.0f + i * 1.5f;

            // Leave a broad east-side gate where the village road passes the yard.
            if (x >= 3.0f && x <= 4.5f)
                continue;

            box(
                vertices, indices,
                {x - 0.07f, 0.0f, -5.0f},
                {x + 0.07f, 1.25f, -4.86f},
                post
            );
        }

        // Keep a broad opening so a full-sized bird can pass without brushing rails.
        for (const auto& segment : {std::pair<float,float>{-6.0f,1.4f},
                                    std::pair<float,float>{5.6f,6.0f}})
        {
            box(vertices,indices,{segment.first,0.72f,-5.0f},{segment.second,0.88f,-4.86f},wood);
            box(vertices,indices,{segment.first,0.30f,-5.0f},{segment.second,0.44f,-4.86f},wood);
        }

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

            box(vertices, indices,
                {x - 0.07f, 0.72f, -5.0f},
                {x + 0.07f, 0.88f, 0.8f},
                wood);

            box(vertices, indices,
                {x - 0.07f, 0.30f, -5.0f},
                {x + 0.07f, 0.44f, 0.8f},
                wood);
        }
    }

    // ============================================================
    // FARM PROP DECORATIONS
    // ============================================================

    void addBench(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        float yaw)
    {
        const glm::vec3 wood(0.48f, 0.32f, 0.18f);
        const glm::vec3 metal(0.42f, 0.44f, 0.46f);

        const glm::mat4 rotation = glm::rotate(
            glm::mat4(1.0f),
            yaw,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        const glm::vec3 offsets[] = {
            {-0.7f, 0.0f, 0.0f},
            {0.7f, 0.0f, 0.0f},
            {-0.7f, 0.0f, -0.3f},
            {0.7f, 0.0f, -0.3f}
        };

        for (const glm::vec3& offset : offsets)
        {
            glm::vec3 leg = glm::vec3(
                rotation * glm::vec4(offset, 1.0f)
            ) + center;

            box(
                vertices, indices,
                {leg.x - 0.06f, 0.0f, leg.z - 0.06f},
                {leg.x + 0.06f, 0.45f, leg.z + 0.06f},
                metal
            );
        }

        glm::vec3 seatCenter = glm::vec3(
            rotation * glm::vec4(0.0f, 0.42f, 0.0f, 1.0f)
        ) + center;

        box(
            vertices, indices,
            {seatCenter.x - 0.85f, seatCenter.y - 0.08f, seatCenter.z - 0.18f},
            {seatCenter.x + 0.85f, seatCenter.y + 0.08f, seatCenter.z + 0.18f},
            wood
        );

        glm::vec3 backCenter = glm::vec3(
            rotation * glm::vec4(0.0f, 0.88f, -0.22f, 1.0f)
        ) + center;

        box(
            vertices, indices,
            {backCenter.x - 0.80f, backCenter.y - 0.32f, backCenter.z - 0.08f},
            {backCenter.x + 0.80f, backCenter.y + 0.08f, backCenter.z + 0.08f},
            wood
        );
    }

    void addHayBale(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        const glm::vec3& center,
        float scale = 1.0f)
    {
        const glm::vec3 hay(0.76f, 0.62f, 0.24f);
        const glm::vec3 band(0.54f, 0.34f, 0.16f);

        box(
            vertices, indices,
            {center.x - 0.42f * scale, center.y, center.z - 0.28f * scale},
            {center.x + 0.42f * scale, center.y + 0.48f * scale, center.z + 0.28f * scale},
            hay
        );

        box(
            vertices, indices,
            {center.x - 0.46f * scale, center.y + 0.17f * scale, center.z - 0.30f * scale},
            {center.x + 0.46f * scale, center.y + 0.20f * scale, center.z + 0.30f * scale},
            band
        );
    }

    void addFenceLine(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        float startX,
        float endX,
        float z,
        float height = 0.9f)
    {
        const glm::vec3 wood(0.31f, 0.17f, 0.08f);
        const glm::vec3 post(0.26f, 0.14f, 0.07f);

        const int count = 10;
        for (int i = 0; i <= count; ++i)
        {
            const float x = startX + (endX - startX) * i / count;
            box(
                vertices, indices,
                {x - 0.08f, 0.0f, z - 0.08f},
                {x + 0.08f, height, z + 0.08f},
                post
            );
        }

        box(
            vertices, indices,
            {startX, 0.48f, z - 0.08f},
            {endX, 0.60f, z + 0.08f},
            wood
        );

        box(
            vertices, indices,
            {startX, 0.20f, z - 0.08f},
            {endX, 0.32f, z + 0.08f},
            wood
        );
    }

    // ============================================================
    // COMPLETE ENVIRONMENT
    // ============================================================

    Mesh makeEnvironment()
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        // --------------------------------------------------------
        // 1. Continuous terrain
        // --------------------------------------------------------

        const glm::vec3 grass(0.20f, 0.42f, 0.17f);

        quad(
            vertices, indices,
            {-35.0f, GROUND_Y, -35.0f},
            { 35.0f, GROUND_Y, -35.0f},
            { 35.0f, GROUND_Y,  35.0f},
            {-35.0f, GROUND_Y,  35.0f},
            grass
        );

        // --------------------------------------------------------
        // 2. Farmhouse fence
        // --------------------------------------------------------

        addFence(vertices, indices);

        // --------------------------------------------------------
        // 3. Natural grass clusters
        // --------------------------------------------------------

        addGrassField(vertices, indices);

        // --------------------------------------------------------
        // 4. Bush clusters
        // --------------------------------------------------------

        const glm::vec3 bushPositions[] = {
            {-14.0f, 0.02f, -2.0f},
            {-18.0f, 0.02f,  5.0f},
            {-22.0f, 0.02f, -9.0f},
            { 16.0f, 0.02f,  4.0f},
            { 21.0f, 0.02f, -3.0f},
            { 18.0f, 0.02f, 11.0f},
            {-12.0f, 0.02f, 17.0f},
            { 12.0f, 0.02f, 20.0f},
            {-24.0f, 0.02f, 19.0f},
            { 25.0f, 0.02f,  7.0f}
        };

        for (int i = 0; i < 10; ++i)
        {
            addBushCluster(
                vertices,
                indices,
                bushPositions[i],
                i
            );
        }

        // --------------------------------------------------------
        // 5. Flower beds
        // --------------------------------------------------------

        addFlowerPatch(
            vertices, indices,
            {-19.0f, 0.0f, -1.0f},
            20, 101
        );

        addFlowerPatch(
            vertices, indices,
            {16.0f, 0.0f, 9.0f},
            22, 202
        );

        addFlowerPatch(
            vertices, indices,
            {-13.0f, 0.0f, 19.0f},
            20, 303
        );

        addFlowerPatch(
            vertices, indices,
            {22.0f, 0.0f, -1.0f},
            18, 404
        );

        // --------------------------------------------------------
        // 6. Rock formations
        // --------------------------------------------------------

        const glm::vec3 rockPositions[] = {
            {-25.0f, 0.0f, -4.0f},
            {-20.0f, 0.0f, 13.0f},
            { 23.0f, 0.0f,  5.0f},
            { 27.0f, 0.0f, -5.0f},
            {-15.0f, 0.0f, -25.0f},
            { 17.0f, 0.0f, 24.0f},
            {-28.0f, 0.0f, 21.0f}
        };

        for (int i = 0; i < 7; ++i)
        {
            addRockCluster(
                vertices,
                indices,
                rockPositions[i],
                501 + i * 7
            );
        }

        // --------------------------------------------------------
        // 7. Farm props and spectator details
        // --------------------------------------------------------

        addBench(vertices, indices, {-5.5f, 0.0f, 9.0f}, 0.25f);
        addBench(vertices, indices, {5.5f, 0.0f, 9.5f}, -0.2f);
        addBench(vertices, indices, {12.0f, 0.0f, -13.0f}, 0.12f);

        addHayBale(vertices, indices, {-9.5f, 0.0f, 0.5f}, 1.2f);
        addHayBale(vertices, indices, {-8.0f, 0.0f, 2.5f}, 0.9f);
        addHayBale(vertices, indices, {10.0f, 0.0f, -7.5f}, 1.05f);
        addHayBale(vertices, indices, {15.0f, 0.0f, 1.5f}, 0.85f);

        addFenceLine(vertices, indices, -12.0f, 12.0f, 21.5f, 1.0f);
        // These barriers sit beyond the outside edge of the racing oval, not across its lanes.
        addFenceLine(vertices, indices, -10.5f, -5.0f, -22.0f, 1.1f);
        addFenceLine(vertices, indices, 6.0f, 12.0f, -22.0f, 1.1f);

        return Mesh(vertices, indices);
    }
}

// ================================================================
// ENVIRONMENT CLASS
// ================================================================

Environment::Environment()
    : mesh(makeEnvironment())
{
}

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
