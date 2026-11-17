#ifndef CHICKEN_VILLAGE_CINEMATIC_TITLES_H
#define CHICKEN_VILLAGE_CINEMATIC_TITLES_H

#include "core/Shader.h"
#include "graphics/Mesh.h"

#include <vector>

class CinematicTitles
{
public:
    CinematicTitles();
    void draw(Shader& shader,int card,float opacity) const;

private:
    std::vector<Mesh> titleMeshes;
};

#endif
