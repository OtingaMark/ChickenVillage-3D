#ifndef CHICKEN_VILLAGE_BUILDING_H
#define CHICKEN_VILLAGE_BUILDING_H

#include "graphics/Mesh.h"

#include <glm/glm.hpp>

class Building
{
public:
    explicit Building(const glm::vec3& position = glm::vec3(0.0f));
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
    glm::vec3 position;
};

#endif
