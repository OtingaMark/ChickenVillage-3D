#ifndef CHICKEN_VILLAGE_HATCHING_EGG_H
#define CHICKEN_VILLAGE_HATCHING_EGG_H
#include "graphics/Mesh.h"
#include <glm/glm.hpp>
#include <vector>
class HatchingEgg
{
public:
    explicit HatchingEgg(const glm::vec3& position);
    // Opening runs from a closed egg (0) to a displaced shell cap (1).
    void setHatchProgress(float value);
    void setCrackProgress(float value);
    void setRockAmount(float radians);
    // Roll the cracked egg onto its side so the hatchling exits at ground height.
    void setRollAngle(float radians);
    void draw(GLuint shaderProgram) const;
private:
    Mesh nestMesh;
    Mesh lowerShell;
    Mesh upperShell;
    std::vector<Mesh> lowerCrackSegments;
    glm::vec3 position;
    float hatchProgress;
    float crackProgress;
    float rockAmount;
    float rollAngle;
};
#endif
