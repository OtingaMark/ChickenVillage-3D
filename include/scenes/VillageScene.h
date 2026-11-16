#ifndef VILLAGE_SCENE_H
#define VILLAGE_SCENE_H

#include "core/Shader.h"
#include "objects/Building.h"
#include "objects/ChickenCoop.h"
#include "objects/Environment.h"
#include "objects/RaceTrack.h"
#include "objects/Road.h"
#include "objects/Tree.h"
#include "objects/Chicken.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

class VillageScene
{
public:
    VillageScene();

    void update(float deltaTime);
    void drawEnvironment(GLuint shaderProgram) const;
    void drawCharacters(Shader& shader) const;

    Chicken& getBabyChick();
    Chicken& getAdultChick();
    Chicken& getRegularChick();
    Chicken& getVillainDuck();

private:
    Environment environment;
    Road road;
    Building farmhouse;
    ChickenCoop chickenCoop;
    RaceTrack raceTrack;
    std::vector<Tree> trees;
    float sceneTime;

    std::unique_ptr<Chicken> babyChick;
    std::unique_ptr<Chicken> adultChick;
    std::unique_ptr<Chicken> regularChick;
    std::unique_ptr<Chicken> villainDuck;

    void createCharacters();
    void updateCharacterMotion(float deltaTime);
};

#endif
