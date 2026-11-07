
#ifndef CHICKEN_VILLAGE_RACE_TRACK_H
#define CHICKEN_VILLAGE_RACE_TRACK_H

#include "graphics/Mesh.h"

class RaceTrack
{
public:
    RaceTrack();
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
};

#endif
