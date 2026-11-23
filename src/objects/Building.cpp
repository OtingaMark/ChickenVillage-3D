#include "objects/Building.h"

// Builds the farmhouse from colored triangle and box helpers, then draws it with one world transform.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>

namespace
{
    void triangle(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
                  const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                  const glm::vec3& color)
    {
        const unsigned int n = static_cast<unsigned int>(v.size());
        v.push_back({a, color});
        v.push_back({b, color});
        v.push_back({c, color});
        ix.insert(ix.end(), {n, n + 1, n + 2});
    }

    void quad(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
              const glm::vec3& a, const glm::vec3& b,
              const glm::vec3& c, const glm::vec3& d,
              const glm::vec3& color)
    {
        triangle(v, ix, a, b, c, color);
        triangle(v, ix, a, c, d, color);
    }

    void box(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
             const glm::vec3& lo, const glm::vec3& hi,
             const glm::vec3& color)
    {
        const float x0=lo.x, y0=lo.y, z0=lo.z;
        const float x1=hi.x, y1=hi.y, z1=hi.z;

        quad(v,ix,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},color);
        quad(v,ix,{x1,y0,z0},{x0,y0,z0},{x0,y1,z0},{x1,y1,z0},color);
        quad(v,ix,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},color);
        quad(v,ix,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},color);
        quad(v,ix,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},color);
        quad(v,ix,{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},color);
    }

    Mesh makeFarmhouse()
    {
        std::vector<Vertex> v;
        std::vector<unsigned int> ix;

        const glm::vec3 wall(0.68f, 0.39f, 0.22f);
        const glm::vec3 wallSide(0.60f, 0.33f, 0.19f);
        const glm::vec3 roof(0.30f, 0.085f, 0.045f);
        const glm::vec3 roofAlt(0.36f, 0.11f, 0.055f);
        const glm::vec3 timber(0.20f, 0.075f, 0.035f);
        const glm::vec3 glass(0.16f, 0.43f, 0.58f);
        const glm::vec3 trim(0.13f, 0.055f, 0.025f);

        // Main walls. The front of the house faces positive Z.
        box(v,ix,{-2.0f,0.0f,-1.6f},{2.0f,2.4f,1.6f},wall);

        // Gable triangles at the front and rear.
        triangle(v,ix,{-2.0f,2.4f,1.605f},{2.0f,2.4f,1.605f},
                 {0.0f,3.62f,1.605f},wall);
        triangle(v,ix,{2.0f,2.4f,-1.605f},{-2.0f,2.4f,-1.605f},
                 {0.0f,3.62f,-1.605f},wallSide);

        // Roof slopes, with a slight overhang.
        quad(v,ix,{-2.35f,2.42f,1.92f},{0.0f,3.72f,1.92f},
             {0.0f,3.72f,-1.92f},{-2.35f,2.42f,-1.92f},roof);
        quad(v,ix,{0.0f,3.72f,1.92f},{2.35f,2.42f,1.92f},
             {2.35f,2.42f,-1.92f},{0.0f,3.72f,-1.92f},roofAlt);

        // Ridge cap and visible roof-end trim.
        box(v,ix,{-0.075f,3.66f,-1.98f},{0.075f,3.78f,1.98f},roofAlt);
        box(v,ix,{-2.36f,2.37f,-1.94f},{-2.27f,2.48f,1.94f},timber);
        box(v,ix,{2.27f,2.37f,-1.94f},{2.36f,2.48f,1.94f},timber);

        // Front door, frame and handle.
        box(v,ix,{-0.48f,0.0f,1.615f},{0.48f,1.72f,1.78f},trim);
        box(v,ix,{-0.39f,0.0f,1.785f},{0.39f,1.63f,1.83f},timber);
        box(v,ix,{0.27f,0.76f,1.835f},{0.34f,0.84f,1.87f},
            {0.88f,0.66f,0.18f});

        // Two front windows with frames, glass and crossbars.
        for (float x : {-1.25f, 1.25f})
        {
            box(v,ix,{x-0.43f,1.10f,1.615f},{x+0.43f,1.98f,1.77f},trim);
            box(v,ix,{x-0.34f,1.19f,1.78f},{x+0.34f,1.89f,1.82f},glass);
            box(v,ix,{x-0.035f,1.19f,1.825f},{x+0.035f,1.89f,1.86f},timber);
            box(v,ix,{x-0.34f,1.52f,1.825f},{x+0.34f,1.58f,1.86f},timber);
            // Small projecting sill.
            box(v,ix,{x-0.50f,1.05f,1.77f},{x+0.50f,1.13f,1.93f},timber);
        }

        // Chimney with a wider cap.
        box(v,ix,{1.05f,2.95f,-0.95f},{1.48f,3.95f,-0.52f},
            {0.30f,0.13f,0.085f});
        box(v,ix,{1.00f,3.90f,-1.00f},{1.53f,4.02f,-0.47f},
            {0.23f,0.09f,0.06f});

        // Simple stone foundation strip.
        box(v,ix,{-2.04f,-0.02f,-1.64f},{2.04f,0.16f,1.64f},
            {0.36f,0.31f,0.24f});

        return Mesh(v,ix);
    }
}

Building::Building(const glm::vec3& position)
    : mesh(makeFarmhouse()), position(position)
{
}

void Building::draw(GLuint shaderProgram) const
{
    const glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    const GLint location = glGetUniformLocation(shaderProgram, "model");
    glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(model));
    mesh.draw();
}
