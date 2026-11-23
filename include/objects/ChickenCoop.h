
#ifndef CHICKEN_VILLAGE_CHICKEN_COOP_H
#define CHICKEN_VILLAGE_CHICKEN_COOP_H

#include "graphics/Mesh.h"
#include <glm/glm.hpp>

// Static coop prop used as the nest shelter in the village environment.
class ChickenCoop
{
public:
    explicit ChickenCoop(
        const glm::vec3& position = glm::vec3(0.0f)
    );

    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
    glm::vec3 position;
};

#endif
