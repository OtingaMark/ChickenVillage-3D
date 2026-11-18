#include "scenes/VillageScene.h"

#include "graphics/CharacterFactory.h"

#include <glm/gtc/matrix_transform.hpp>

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
        std::vector<Vertex> headVertices;
        std::vector<unsigned int> headIndices;
        std::array<std::vector<Vertex>,2> wingVertices;
        std::array<std::vector<unsigned int>,2> wingIndices;

        CharacterFactory::loadCharacter(path, vertices, indices, fallbackColour,
                                        &headVertices,&headIndices,&wingVertices,&wingIndices);

        auto chicken = std::make_unique<Chicken>(vertices,indices,headVertices,headIndices,
                                                 wingVertices,wingIndices);
        chicken->setPosition(position);
        chicken->setRotation(glm::vec3(0.0f, yaw, 0.0f));
        chicken->setScale(glm::vec3(scale));
        chicken->setAnimation(animation);

        return chicken;
    }

}

VillageScene::VillageScene()
    : environment(),
      road(),
      farmhouse(glm::vec3(0.0f, 0.0f, 0.0f)),
      chickenCoop(glm::vec3(-8.0f, 0.0f, -4.5f)),
      raceTrack(),
      championshipBoard(glm::vec3(13.0f, 0.0f, -6.0f)),
      hatchingEgg(glm::vec3(-8.0f, 0.58f, -7.20f)),
      raceFans(),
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
        glm::vec3(-8.0f, 0.0f, -3.65f),
        0.55f,
        glm::radians(18.0f),
        ChickenAnimation::Idle
    );

    adultChick = makeCharacter(
        "assets/AdultSpecialChick.obj",
        glm::vec3(0.20f, 0.48f, 0.88f),
        glm::vec3(-4.0f, 0.0f, -3.0f),
        0.85f,
        glm::radians(12.0f),
        ChickenAnimation::Walking
    );

    regularChick = makeCharacter(
        "assets/RegularChicken.obj",
        glm::vec3(0.95f, 0.72f, 0.18f),
        glm::vec3(-10.5f, 0.0f, -4.5f),
        0.85f,
        glm::radians(-6.0f),
        ChickenAnimation::Walking
    );

    villainDuck = makeCharacter(
        "assets/VillainDuck.obj",
        glm::vec3(0.55f, 0.29f, 0.12f),
        glm::vec3(11.0f, 0.0f, -3.8f),
        0.85f,
        glm::radians(-18.0f),
        ChickenAnimation::Running
    );
}

void VillageScene::updateCharacterMotion(float deltaTime)
{
    sceneTime += deltaTime;
    // CinematicController owns animal movement and collision resolution.
    // Independent patrols here could move an animal through walls between shots.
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
    // Hold the stadium back until race day; only the board and village appear earlier.
    if(sceneTime>=115.0f)
        raceTrack.draw(shaderProgram);
    // Reveal the crowd with the starting-line coverage instead of during the hatching act.
    if(sceneTime>=126.0f)
        raceFans.draw(shaderProgram, sceneTime);
    // The referee appears with the race setup and lowers the flag at the start.
    if(sceneTime>=115.0f && sceneTime<149.5f)
        raceReferee.draw(shaderProgram,sceneTime);
    championshipBoard.draw(shaderProgram);
    hatchingEgg.draw(shaderProgram);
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

HatchingEgg& VillageScene::getHatchingEgg()
{
    return hatchingEgg;
}
