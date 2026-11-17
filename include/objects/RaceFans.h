#ifndef CHICKEN_VILLAGE_RACE_FANS_H
#define CHICKEN_VILLAGE_RACE_FANS_H

#include "graphics/Mesh.h"
#include <vector>

class RaceFans
{
public:
    RaceFans();
    void draw(GLuint shaderProgram, float elapsedTime) const;

private:
    std::vector<Mesh> fanMeshes;
};

#endif
