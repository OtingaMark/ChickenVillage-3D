#ifndef CHICKEN_VILLAGE_CINEMATIC_TITLES_H
#define CHICKEN_VILLAGE_CINEMATIC_TITLES_H

#include "core/Shader.h"
#include "graphics/Mesh.h"

#include <vector>

// Owns screen-space title-card meshes selected by the cinematic timeline.
class CinematicTitles
{
public:
    CinematicTitles();
    void draw(Shader& shader,int card,float opacity) const;

private:
    std::vector<Mesh> titleMeshes;
};

#endif
