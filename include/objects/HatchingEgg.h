#ifndef CHICKEN_VILLAGE_HATCHING_EGG_H
#define CHICKEN_VILLAGE_HATCHING_EGG_H
#include "graphics/Mesh.h"
#include <glm/glm.hpp>
class HatchingEgg
{
public:
    explicit HatchingEgg(const glm::vec3& position);
    // Progress runs from a closed egg (0) to two visibly opened shell halves (1).
    void setHatchProgress(float value);
    void draw(GLuint shaderProgram) const;
private:
    Mesh nestMesh;
    Mesh lowerShell;
    Mesh upperShell;
    glm::vec3 position;
    float hatchProgress;
};
#endif
