#ifndef CHICKEN_VILLAGE_CHAMPIONSHIP_BOARD_H
#define CHICKEN_VILLAGE_CHAMPIONSHIP_BOARD_H

#include "graphics/Mesh.h"
#include <glm/glm.hpp>

// Ten-year duck championship prop placed beside the track entrance.
class ChampionshipBoard
{
public:
    explicit ChampionshipBoard(const glm::vec3& position);
    void draw(GLuint shaderProgram) const;

private:
    Mesh mesh;
    glm::vec3 position;
};

#endif
