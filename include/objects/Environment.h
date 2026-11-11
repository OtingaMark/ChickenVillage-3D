
#ifndef CHICKEN_VILLAGE_ENVIRONMENT_H
#define CHICKEN_VILLAGE_ENVIRONMENT_H

#include "graphics/Mesh.h"

class Environment
{
public:
    Environment();
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
};

#endif
