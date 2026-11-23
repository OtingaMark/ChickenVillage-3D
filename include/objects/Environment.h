
#ifndef CHICKEN_VILLAGE_ENVIRONMENT_H
#define CHICKEN_VILLAGE_ENVIRONMENT_H

#include "graphics/Mesh.h"

// Base terrain and vegetation meshes shared by every cinematic shot.
class Environment
{
public:
    Environment();
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
};

#endif
