
#ifndef CHICKEN_H
#define CHICKEN_H

#include "graphics/Mesh.h"
#include "core/Shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <memory>
#include <vector>

// Available animation states for a chicken.
enum class ChickenAnimation
{
    Idle,
    Watching,
    Hatching,   // Push and kick while the shell opening widens.
    Recovering, // Rest immediately after clearing the egg.
    Wobbling,   // Brief balance attempts before independent steps.
    FirstSteps, // Short, low-speed gait used beside the nest.
    Walking,
    Running,
    Celebrating,
    Disappointed
};

// Procedural bird actor with separate body/head/wings and distance-driven leg IK.
class Chicken
{
private:
    std::unique_ptr<Mesh> mesh;
    // Head pivot is independent so the bird can peck, look around and nod.
    std::unique_ptr<Mesh> headMesh;
    // Three-part leg chains give the birds visible hip, hock and foot articulation.
    std::unique_ptr<Mesh> upperLegMesh;
    std::unique_ptr<Mesh> lowerLegMesh;
    std::unique_ptr<Mesh> footMesh;
    // Independent wings flap for balance and celebration.
    std::array<std::unique_ptr<Mesh>,2> wingMeshes;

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
    // Integrates travelled distance so stance and swing stay synchronized with routes.
    float gaitPhase;
    float hatchPose;
    float groundHeight;
    float locomotionSpeed;
    float opacity;
    // 1 is freshly wet plumage; 0 is fully dried, normal feather shading.
    float featherWetness;

public:
    Chicken(
        const std::vector<Vertex>& vertices,
        const std::vector<unsigned int>& indices,
        const std::vector<Vertex>& headVertices = {},
        const std::vector<unsigned int>& headIndices = {},
        const std::array<std::vector<Vertex>,2>& wingVertices = {},
        const std::array<std::vector<unsigned int>,2>& wingIndices = {}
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

    // Reveal a hatchling in stages: head, body, wings, then legs.
    void setHatchPose(float progress);
    // Opacity supports intentional character reveals and cinematic transitions.
    void setOpacity(float value);
    float getOpacity() const;
    // Keep the support foot on the height of grass or the raised race surface.
    void setGroundHeight(float height);
    // Speed controls stance duration so a planted foot moves with the ground.
    void setLocomotionSpeed(float worldUnitsPerSecond);
    // Adjusts colour, highlight and slight feather compression during drying.
    void setFeatherWetness(float value);

    // Animation controls.
    void setAnimation(ChickenAnimation newAnimation);

    ChickenAnimation getAnimation() const;
};

#endif
