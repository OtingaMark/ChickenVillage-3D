
#include "objects/ChickenCoop.h"

// Procedurally assembles the coop, including an open front so the nest is visible from the yard.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <utility>
#include <vector>

namespace
{
    void triangle(
        std::vector<Vertex>& v,
        std::vector<unsigned int>& ix,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& color
    )
    {
        unsigned int n = static_cast<unsigned int>(v.size());

        v.push_back({a, color});
        v.push_back({b, color});
        v.push_back({c, color});

        ix.insert(ix.end(), {n, n + 1, n + 2});
    }

    void quad(
        std::vector<Vertex>& v,
        std::vector<unsigned int>& ix,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& color
    )
    {
        triangle(v, ix, a, b, c, color);
        triangle(v, ix, a, c, d, color);
    }

    void box(
        std::vector<Vertex>& v,
        std::vector<unsigned int>& ix,
        const glm::vec3& lo,
        const glm::vec3& hi,
        const glm::vec3& color
    )
    {
        float x0=lo.x, y0=lo.y, z0=lo.z;
        float x1=hi.x, y1=hi.y, z1=hi.z;

        quad(v,ix,
            {x0,y0,z1},{x1,y0,z1},
            {x1,y1,z1},{x0,y1,z1},color);

        quad(v,ix,
            {x1,y0,z0},{x0,y0,z0},
            {x0,y1,z0},{x1,y1,z0},color);

        quad(v,ix,
            {x0,y0,z0},{x0,y0,z1},
            {x0,y1,z1},{x0,y1,z0},color);

        quad(v,ix,
            {x1,y0,z1},{x1,y0,z0},
            {x1,y1,z0},{x1,y1,z1},color);

        quad(v,ix,
            {x0,y1,z1},{x1,y1,z1},
            {x1,y1,z0},{x0,y1,z0},color);

        quad(v,ix,
            {x0,y0,z0},{x1,y0,z0},
            {x1,y0,z1},{x0,y0,z1},color);
    }

    Mesh createCoop()
    {
        std::vector<Vertex> v;
        std::vector<unsigned int> ix;

        const glm::vec3 wood(0.43f,0.24f,0.11f);
        const glm::vec3 darkWood(0.25f,0.12f,0.055f);
        const glm::vec3 roof(0.28f,0.09f,0.045f);
        const glm::vec3 wire(0.38f,0.39f,0.34f);
        const glm::vec3 opening(0.08f,0.07f,0.045f);

        // Four raised legs.
        for (float x : {-1.0f, 1.0f})
        {
            for (float z : {-0.75f, 0.75f})
            {
                box(v,ix,
                    {x-0.10f,-0.55f,z-0.10f},
                    {x+0.10f,0.35f,z+0.10f},
                    darkWood);
            }
        }

        // Side posts and a header leave a real open doorway instead of a painted-on opening.
        box(v,ix,{-1.25f,0.25f,-0.95f},{-0.42f,1.85f,0.95f},wood);
        box(v,ix,{ 0.42f,0.25f,-0.95f},{ 1.25f,1.85f,0.95f},wood);
        box(v,ix,{-0.42f,0.25f,-0.95f},{ 0.42f,0.42f,0.95f},wood);
        box(v,ix,{-0.42f,1.25f,-0.95f},{ 0.42f,1.85f,0.95f},wood);
        // A dark rear panel makes the doorway read as a shallow interior space.
        box(v,ix,{-0.42f,0.42f,-0.95f},{0.42f,1.25f,-0.90f},opening);

        // Small entrance ramp.
        box(v,ix,
            {-0.48f,-0.30f,0.95f},
            { 0.48f,-0.20f,1.75f},
            darkWood);

        // Side ventilation openings.
        for (float x : {-1.27f, 1.27f})
        {
            box(v,ix,
                {x-0.02f,1.05f,-0.38f},
                {x+0.02f,1.48f,0.38f},
                opening);

            for (int i=0; i<5; ++i)
            {
                float z=-0.30f+i*0.15f;

                box(v,ix,
                    {x-0.04f,1.05f,z},
                    {x+0.04f,1.48f,z+0.035f},
                    wire);
            }
        }

        // Roof slopes.
        quad(v,ix,
            {-1.50f,1.88f,1.10f},
            {0.0f,2.75f,1.10f},
            {0.0f,2.75f,-1.10f},
            {-1.50f,1.88f,-1.10f},
            roof);

        quad(v,ix,
            {0.0f,2.75f,1.10f},
            {1.50f,1.88f,1.10f},
            {1.50f,1.88f,-1.10f},
            {0.0f,2.75f,-1.10f},
            roof);

        // Roof ridge.
        box(v,ix,
            {-0.08f,2.68f,-1.12f},
            { 0.08f,2.82f, 1.12f},
            darkWood);

        // Front and rear gable faces.
        triangle(v,ix,
            {-1.25f,1.85f,0.96f},
            { 1.25f,1.85f,0.96f},
            { 0.0f,2.58f,0.96f},
            wood);

        triangle(v,ix,
            { 1.25f,1.85f,-0.96f},
            {-1.25f,1.85f,-0.96f},
            { 0.0f,2.58f,-0.96f},
            wood);

        // Decorative front boards stop at the doorway edges, keeping the exit clear.
        for (int i=0; i<4; ++i)
        {
            float y=0.48f+i*0.32f;
            for(const auto& side : {std::pair<float,float>{-1.28f,-0.48f},
                                    std::pair<float,float>{0.48f,1.28f}})
                box(v,ix,{side.first,y,0.975f},{side.second,y+0.035f,1.015f},darkWood);
        }

        return Mesh(v,ix);
    }
}

ChickenCoop::ChickenCoop(const glm::vec3& position)
    : mesh(createCoop()), position(position)
{
}

void ChickenCoop::draw(GLuint shaderProgram) const
{
    glm::mat4 model(1.0f);
    model=glm::translate(model,position);

    GLint location=
        glGetUniformLocation(shaderProgram,"model");

    glUniformMatrix4fv(
        location,1,GL_FALSE,glm::value_ptr(model)
    );

    mesh.draw();
}
