#include "scenes/VillageScene.h"

#include "graphics/CharacterFactory.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <vector>

namespace
{
    std::unique_ptr<Chicken> makeCharacter(
        const std::string& path,
        const glm::vec3& fallbackColour,
        const glm::vec3& position,
        float scale,
        float yaw,
        ChickenAnimation animation = ChickenAnimation::Idle
    )
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        CharacterFactory::loadCharacter(path, vertices, indices, fallbackColour);

        auto chicken = std::make_unique<Chicken>(vertices, indices);
        chicken->setPosition(position);
        chicken->setRotation(glm::vec3(0.0f, yaw, 0.0f));
        chicken->setScale(glm::vec3(scale));
        chicken->setAnimation(animation);

        return chicken;
    }

    glm::vec3 patrolPosition(
        float time,
        const glm::vec3& center,
        float radiusX,
        float radiusZ,
        float phase = 0.0f,
        float heightWave = 0.0f
    )
    {
        return glm::vec3(
            center.x + radiusX * std::sin(time + phase),
            center.y + heightWave * std::sin(time * 2.0f + phase),
            center.z + radiusZ * std::cos(time + phase)
        );
    }
}

VillageScene::VillageScene()
    : environment(),
      road(),
      farmhouse(glm::vec3(0.0f, 0.0f, 0.0f)),
      chickenCoop(glm::vec3(-8.0f, 0.0f, -4.5f)),
      raceTrack(),
      sceneTime(0.0f)
{
    trees.emplace_back(glm::vec3(-24.0f, 0.0f, 2.0f), 1.25f, 0);
    trees.emplace_back(glm::vec3(-18.0f, 0.0f, 14.0f), 1.15f, 1);
    trees.emplace_back(glm::vec3(-12.0f, 0.0f, 19.0f), 1.35f, 2);
    trees.emplace_back(glm::vec3(12.0f, 0.0f, 18.0f), 1.10f, 3);
    trees.emplace_back(glm::vec3(17.0f, 0.0f, 7.0f), 1.14f, 1);
    trees.emplace_back(glm::vec3(20.0f, 0.0f, -6.0f), 1.20f, 0);
    trees.emplace_back(glm::vec3(23.5f, 0.0f, -18.0f), 1.30f, 2);
    trees.emplace_back(glm::vec3(-18.5f, 0.0f, -23.0f), 1.22f, 3);
    trees.emplace_back(glm::vec3(1.0f, 0.0f, -21.0f), 1.00f, 1);
    trees.emplace_back(glm::vec3(-7.0f, 0.0f, 12.0f), 0.95f, 2);

    createCharacters();
}

void VillageScene::createCharacters()
{
    babyChick = makeCharacter(
        "assets/BabySpecialChick.obj",
        glm::vec3(0.16f, 0.43f, 0.88f),
        glm::vec3(-7.5f, 0.0f, -1.5f),
        0.55f,
        glm::radians(18.0f),
        ChickenAnimation::Idle
    );

    adultChick = makeCharacter(
        "assets/AdultSpecialChick.obj",
        glm::vec3(0.20f, 0.48f, 0.88f),
        glm::vec3(-1.5f, 0.0f, 0.5f),
        0.85f,
        glm::radians(12.0f),
        ChickenAnimation::Walking
    );

    regularChick = makeCharacter(
        "assets/RegularChicken.obj",
        glm::vec3(0.95f, 0.72f, 0.18f),
        glm::vec3(4.0f, 0.0f, -2.5f),
        0.85f,
        glm::radians(-6.0f),
        ChickenAnimation::Walking
    );

    villainDuck = makeCharacter(
        "assets/VillainDuck.obj",
        glm::vec3(0.55f, 0.29f, 0.12f),
        glm::vec3(9.0f, 0.0f, -3.0f),
        0.85f,
        glm::radians(-18.0f),
        ChickenAnimation::Running
    );
}

void VillageScene::updateCharacterMotion(float deltaTime)
{
    sceneTime += deltaTime;

    const float cycle = std::fmod(sceneTime, 18.0f);

    if (babyChick)
    {
        const glm::vec3 anchor(-7.5f, 0.0f, -1.5f);
        babyChick->setPosition(
            patrolPosition(sceneTime * 0.80f, anchor, 1.4f, 1.1f, 0.0f, 0.25f)
        );
        babyChick->setAnimation(
            cycle < 8.0f ? ChickenAnimation::Idle : ChickenAnimation::Walking
        );
    }

    if (adultChick)
    {
        const glm::vec3 anchor(-1.5f, 0.0f, 0.5f);
        adultChick->setPosition(
            patrolPosition(sceneTime * 1.05f, anchor, 3.5f, 2.0f, 0.8f, 0.35f)
        );
        adultChick->setAnimation(
            cycle < 5.0f ? ChickenAnimation::Walking : ChickenAnimation::Running
        );
    }

    if (regularChick)
    {
        const glm::vec3 anchor(4.0f, 0.0f, -2.5f);
        regularChick->setPosition(
            patrolPosition(sceneTime * 0.95f, anchor, 2.2f, 1.6f, 1.7f, 0.30f)
        );
        regularChick->setAnimation(
            cycle < 12.0f ? ChickenAnimation::Walking : ChickenAnimation::Running
        );
    }

    if (villainDuck)
    {
        const glm::vec3 anchor(9.0f, 0.0f, -3.0f);
        villainDuck->setPosition(
            patrolPosition(sceneTime * 1.30f, anchor, 5.8f, 3.6f, 1.2f, 0.40f)
        );
        villainDuck->setAnimation(
            cycle < 6.0f ? ChickenAnimation::Running : ChickenAnimation::Walking
        );
    }
}

void VillageScene::update(float deltaTime)
{
    updateCharacterMotion(deltaTime);

    if (babyChick) babyChick->update(deltaTime);
    if (adultChick) adultChick->update(deltaTime);
    if (regularChick) regularChick->update(deltaTime);
    if (villainDuck) villainDuck->update(deltaTime);
}

void VillageScene::drawEnvironment(GLuint shaderProgram) const
{
    environment.draw(shaderProgram);
    road.draw(shaderProgram);
    raceTrack.draw(shaderProgram);
    chickenCoop.draw(shaderProgram);
    farmhouse.draw(shaderProgram);

    for (const Tree& tree : trees)
    {
        tree.draw(shaderProgram);
    }
}

void VillageScene::drawCharacters(Shader& shader) const
{
    if (babyChick) babyChick->draw(shader);
    if (adultChick) adultChick->draw(shader);
    if (regularChick) regularChick->draw(shader);
    if (villainDuck) villainDuck->draw(shader);
}

Chicken& VillageScene::getBabyChick()
{
    return *babyChick;
}

Chicken& VillageScene::getAdultChick()
{
    return *adultChick;
}

Chicken& VillageScene::getRegularChick()
{
    return *regularChick;
}

Chicken& VillageScene::getVillainDuck()
{
    return *villainDuck;
}
