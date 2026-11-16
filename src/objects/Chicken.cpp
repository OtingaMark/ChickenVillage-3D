
#include "objects/Chicken.h"

#include <cmath>
#include <algorithm>

Chicken::Chicken(
    const std::vector<Vertex>& vertices,
    const std::vector<unsigned int>& indices
)
    : basePosition(0.0f),
      position(0.0f),
      baseRotation(0.0f),
      rotation(0.0f),
      scale(1.0f),
      animation(ChickenAnimation::Idle),
      animationTime(0.0f),
      travelDistance(0.0f)
{
    mesh = std::make_unique<Mesh>(vertices, indices);
}

void Chicken::setPosition(const glm::vec3& newPosition)
{
    basePosition = newPosition;
    position = newPosition;

    // Reset movement whenever a new starting position is assigned.
    travelDistance = 0.0f;
}

glm::vec3 Chicken::getPosition() const
{
    return position;
}

void Chicken::setRotation(const glm::vec3& newRotation)
{
    baseRotation = newRotation;
    rotation = newRotation;
}

void Chicken::setScale(const glm::vec3& newScale)
{
    scale = newScale;
}

glm::vec3 Chicken::getScale() const
{
    return scale;
}

void Chicken::setAnimation(ChickenAnimation newAnimation)
{
    if (animation != newAnimation)
    {
        animation = newAnimation;

        // Restart the animation cycle.
        animationTime = 0.0f;
        travelDistance = 0.0f;
    }
}

ChickenAnimation Chicken::getAnimation() const
{
    return animation;
}

void Chicken::update(float deltaTime)
{
    // Prevent unusually large time steps from causing sudden jumps.
    deltaTime = std::clamp(deltaTime, 0.0f, 0.05f);

    animationTime += deltaTime;

    // Always begin from the assigned position.
    // This preserves placement while layering animation on top.
    position = basePosition;
    rotation = baseRotation;

    const float idleBob = std::sin(animationTime * 2.6f);

    switch (animation)
    {
        case ChickenAnimation::Idle:
        {
            // Gentle breathing and idle motion without drifting away from the anchor.
            position.y += 0.03f * idleBob;
            position.z += 0.08f * std::sin(animationTime * 1.7f);

            rotation.z += 0.022f * idleBob;
            rotation.x += 0.06f * std::sin(animationTime * 1.5f);
            break;
        }

        case ChickenAnimation::Walking:
        {
            // Use bounded body motion instead of a steadily increasing x offset.
            const float stride = std::sin(animationTime * 7.0f);

            position.x += 0.12f * std::sin(animationTime * 3.0f);
            position.y += 0.07f * std::abs(stride);
            position.z += 0.10f * std::sin(animationTime * 5.0f);

            rotation.z += 0.10f * stride;
            rotation.x += 0.12f * std::sin(animationTime * 7.0f + 0.8f);
            rotation.y += 0.12f * std::sin(animationTime * 3.2f);
            break;
        }

        case ChickenAnimation::Running:
        {
            // Faster cycles with a stronger body bounce and tilt.
            const float stride = std::sin(animationTime * 12.0f);

            position.x += 0.20f * std::sin(animationTime * 5.0f);
            position.y += 0.16f * std::abs(stride);
            position.z += 0.14f * std::sin(animationTime * 7.0f);

            rotation.z += 0.18f * stride;
            rotation.x += 0.20f * std::sin(animationTime * 12.0f + 1.2f);
            rotation.y += 0.16f * std::sin(animationTime * 4.5f);
            break;
        }
    }
}

void Chicken::draw(Shader& shader) const
{
    if (!mesh || !mesh->valid())
    {
        return;
    }

    glm::mat4 model(1.0f);

    // Apply translation.
    model = glm::translate(model, position);

    // Apply rotation.
    model = glm::rotate(
        model,
        rotation.x,
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    model = glm::rotate(
        model,
        rotation.y,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    model = glm::rotate(
        model,
        rotation.z,
        glm::vec3(0.0f, 0.0f, 1.0f)
    );

    // Apply scale.
    model = glm::scale(model, scale);

    shader.setMat4("model", model);

    mesh->draw();
}
