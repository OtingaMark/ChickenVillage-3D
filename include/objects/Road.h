#ifndef CHICKEN_VILLAGE_ROAD_H
#define CHICKEN_VILLAGE_ROAD_H

#include "graphics/Mesh.h"

class Road
{
public:
    Road();
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
};

#endif
