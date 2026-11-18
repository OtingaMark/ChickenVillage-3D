#ifndef CHICKEN_VILLAGE_RACE_REFEREE_H
#define CHICKEN_VILLAGE_RACE_REFEREE_H

#include "graphics/Mesh.h"

class RaceReferee
{
public:
    RaceReferee();
    void draw(GLuint shaderProgram,float elapsedTime) const;

private:
    Mesh birdMesh;
    Mesh signalFlagMesh;
};

#endif
