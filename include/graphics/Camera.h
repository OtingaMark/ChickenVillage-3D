
#ifndef CAMERA_H
#define CAMERA_H

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// Perspective camera supporting both manual input and authored cinematic poses.
class Camera
{
private:
    // Camera position and orientation.
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;

    // Camera rotation angles.
    float yaw;
    float pitch;

    // Camera movement and mouse settings.
    float movementSpeed;
    float mouseSensitivity;
    float zoom;

    // Mouse tracking.
    float lastMouseX;
    float lastMouseY;
    bool firstMouse;

    // Recalculate camera direction after rotation.
    void updateCameraVectors();

    // GLFW input callbacks.
    static void mouseCallback(
        GLFWwindow* window,
        double xpos,
        double ypos
    );

    static void scrollCallback(
        GLFWwindow* window,
        double xOffset,
        double yOffset
    );

public:
    // Create the camera with a village overview position.
    Camera();

    // Connect camera controls to the application window.
    void attachToWindow(GLFWwindow* window);

    // Process keyboard movement.
    void processKeyboard(
        GLFWwindow* window,
        float deltaTime
    );

    // Set a cinematic camera pose while keeping the manual controls available.
    void setPose(const glm::vec3& newPosition, const glm::vec3& target);

    // Return the camera view and projection matrices.
    glm::mat4 getViewMatrix() const;

    glm::mat4 getProjectionMatrix(
        float aspectRatio
    ) const;

    // Mouse and scroll controls.
    void processMouseMovement(
        float xpos,
        float ypos
    );

    void processMouseScroll(float yOffset);

    // Return current camera position.
    glm::vec3 getPosition() const;
};

#endif
