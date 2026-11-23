#include "objects/Road.h"

// Defines a curved dirt path from sampled centerline points and triangulates its shoulders.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <vector>

namespace
{
    struct RoadPoint
    {
        float x;
        float z;
        float halfWidth;
    };

    glm::vec3 soilColor(float x, float z)
    {
        const float noise =
            0.45f * std::sin(x * 5.0f + z * 2.7f) +
            0.30f * std::cos(z * 4.3f - x * 3.2f) +
            0.25f * std::sin((x + z) * 7.0f);

        const float shade = noise * 0.025f;
        return {
            0.40f + shade,
            0.235f + shade * 0.65f,
            0.12f + shade * 0.35f
        };
    }

    void triangle(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
                  const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                  const glm::vec3& ca, const glm::vec3& cb, const glm::vec3& cc)
    {
        const unsigned int n = static_cast<unsigned int>(v.size());
        v.push_back({a,ca});
        v.push_back({b,cb});
        v.push_back({c,cc});
        ix.insert(ix.end(), {n,n+1,n+2});
    }

    Mesh makeRoad()
    {
        std::vector<Vertex> v;
        std::vector<unsigned int> ix;

        const RoadPoint controls[] = {
            { 0.00f, 12.0f, 2.20f },
            { 0.35f,  9.5f, 2.00f },
            { 0.20f,  7.0f, 1.85f },
            { 1.10f,  4.2f, 1.70f },
            { 1.40f,  1.0f, 1.55f },
            { 2.40f, -2.0f, 1.40f },
            { 4.20f, -7.0f, 1.80f }
        };

        constexpr int controlCount = 6;
        constexpr int steps = 16;
        constexpr float y = -0.025f;

        std::vector<RoadPoint> points;
        for (int segment = 0; segment < controlCount; ++segment)
        {
            for (int step = 0; step < steps; ++step)
            {
                const float t = static_cast<float>(step) / steps;
                RoadPoint p {
                    controls[segment].x +
                        (controls[segment+1].x-controls[segment].x)*t,
                    controls[segment].z +
                        (controls[segment+1].z-controls[segment].z)*t,
                    controls[segment].halfWidth +
                        (controls[segment+1].halfWidth-controls[segment].halfWidth)*t
                };
                p.halfWidth += std::sin(p.z * 3.1f) * 0.045f;
                points.push_back(p);
            }
        }
        points.push_back(controls[controlCount]);

        for (std::size_t i = 0; i + 1 < points.size(); ++i)
        {
            const RoadPoint& p = points[i];
            const RoadPoint& q = points[i+1];

            const glm::vec3 left(
                p.x-p.halfWidth+std::sin(p.z*4.2f)*0.07f, y, p.z);
            const glm::vec3 right(
                p.x+p.halfWidth+std::cos(p.z*3.7f)*0.07f, y, p.z);
            const glm::vec3 nextLeft(
                q.x-q.halfWidth+std::sin(q.z*4.2f)*0.07f, y, q.z);
            const glm::vec3 nextRight(
                q.x+q.halfWidth+std::cos(q.z*3.7f)*0.07f, y, q.z);

            triangle(v,ix,left,right,nextRight,
                     soilColor(left.x,left.z),
                     soilColor(right.x,right.z),
                     soilColor(nextRight.x,nextRight.z));
            triangle(v,ix,left,nextRight,nextLeft,
                     soilColor(left.x,left.z),
                     soilColor(nextRight.x,nextRight.z),
                     soilColor(nextLeft.x,nextLeft.z));
        }

        // Embedded pebbles. Their slight height offset prevents z-fighting.
        struct Pebble { float x,z,r; };
        const Pebble pebbles[] = {
            {-0.85f,9.0f,0.10f},{0.72f,8.0f,0.12f},
            {-0.52f,7.1f,0.09f},{0.88f,6.0f,0.11f},
            {-0.82f,5.2f,0.12f},{0.55f,4.3f,0.09f},
            {-0.58f,3.3f,0.10f},{0.65f,2.6f,0.11f}
        };

        for (const Pebble& p : pebbles)
        {
            const glm::vec3 center(p.x,y+0.006f,p.z);
            const glm::vec3 color(0.48f,0.42f,0.32f);
            constexpr int sides = 7;
            for (int s=0; s<sides; ++s)
            {
                const float a1 = 6.2831853f*s/sides;
                const float a2 = 6.2831853f*(s+1)/sides;
                const glm::vec3 a(center.x+std::cos(a1)*p.r,center.y,
                                  center.z+std::sin(a1)*p.r);
                const glm::vec3 b(center.x+std::cos(a2)*p.r,center.y,
                                  center.z+std::sin(a2)*p.r);
                triangle(v,ix,center,a,b,color,color,color);
            }
        }

        return Mesh(v,ix);
    }
}

Road::Road() : mesh(makeRoad()) {}

void Road::draw(GLuint shaderProgram) const
{
    const glm::mat4 model(1.0f);
    const GLint location = glGetUniformLocation(shaderProgram,"model");
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(model));
    mesh.draw();
}
