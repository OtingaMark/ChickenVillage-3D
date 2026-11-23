
#ifndef CHICKEN_VILLAGE_TREE_H
#define CHICKEN_VILLAGE_TREE_H

#include "graphics/Mesh.h"
#include <glm/glm.hpp>

// One procedural tree instance; scale and variation are fixed at construction.
class Tree
{
public:
    Tree(
        const glm::vec3& position,
        float scale = 1.0f,
        int variation = 0
    );

    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
    glm::vec3 position;
    float scale;
};

#endif
