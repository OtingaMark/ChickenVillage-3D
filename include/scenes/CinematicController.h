#ifndef CHICKEN_VILLAGE_CINEMATIC_CONTROLLER_H
#define CHICKEN_VILLAGE_CINEMATIC_CONTROLLER_H

#include "scenes/VillageScene.h"
#include "graphics/Camera.h"

// Single source of story timing, character routes, collisions, titles and camera shots.
class CinematicController
{
public:
    // One authoritative 150-second trailer timeline (4,500 frames at 30 FPS).
    static constexpr float Duration = 150.0f;
    static constexpr int TargetFrameRate = 30;
    static constexpr int TargetFrameCount = static_cast<int>(Duration) * TargetFrameRate;
    CinematicController();
    void update(float deltaTime, VillageScene& scene, Camera& camera);
    void togglePause();
    void restart();
    float elapsed() const { return time; }
    bool paused() const { return isPaused; }
    int titleCard() const;
    float titleOpacity() const;
    float brightness() const;

private:
    float time;
    bool isPaused;
    glm::vec3 cameraPosition;
    glm::vec3 cameraTarget;
};

#endif
