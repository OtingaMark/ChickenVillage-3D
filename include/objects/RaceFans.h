#ifndef CHICKEN_VILLAGE_RACE_FANS_H
#define CHICKEN_VILLAGE_RACE_FANS_H

#include "graphics/Mesh.h"
#include <vector>

// Fixed crowd meshes animated with small time-based cheering motions.
class RaceFans
{
public:
    RaceFans();
    void draw(GLuint shaderProgram, float elapsedTime) const;

private:
    std::vector<Mesh> fanMeshes;
};

#endif
