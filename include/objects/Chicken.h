
#ifndef CHICKEN_H
#define CHICKEN_H

#include "graphics/Mesh.h"
#include "core/Shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <vector>

// Available animation states for a chicken.
enum class ChickenAnimation
{
    Idle,
    Walking,
    Running
};

class Chicken
{
private:
    std::unique_ptr<Mesh> mesh;
    // Head pivot is independent so the bird can peck, look around and nod.
    std::unique_ptr<Mesh> headMesh;
    // A separate paired leg mesh lets the feet alternate in gait animation.
    std::unique_ptr<Mesh> legMesh;

    // Original position and current position.
    glm::vec3 basePosition;
    glm::vec3 position;

    // Original rotation and current rotation.
    glm::vec3 baseRotation;
    glm::vec3 rotation;

    glm::vec3 scale;

    // Animation information.
    ChickenAnimation animation;
    float animationTime;
    float travelDistance;

public:
    Chicken(
        const std::vector<Vertex>& vertices,
        const std::vector<unsigned int>& indices,
        const std::vector<Vertex>& headVertices = {},
        const std::vector<unsigned int>& headIndices = {}
    );

    // Updates animation using elapsed frame time.
    void update(float deltaTime);

    // Renders the chicken.
    void draw(Shader& shader) const;

    // Position controls.
    void setPosition(const glm::vec3& newPosition);

    glm::vec3 getPosition() const;

    // Rotation controls.
    void setRotation(const glm::vec3& newRotation);

    // Size controls.
    void setScale(const glm::vec3& newScale);

    glm::vec3 getScale() const;

    // Animation controls.
    void setAnimation(ChickenAnimation newAnimation);

    ChickenAnimation getAnimation() const;
};

#endif
