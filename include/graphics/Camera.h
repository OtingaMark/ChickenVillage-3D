#ifndef CAMERA_H
#define CAMERA_H

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

class Camera
{
private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;

    float yaw;
    float pitch;

    float movementSpeed;
    float mouseSensitivity;
    float zoom;

    float lastMouseX;
    float lastMouseY;
    bool firstMouse;

    void updateCameraVectors();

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
    Camera();

    void attachToWindow(GLFWwindow* window);

    void processKeyboard(
        GLFWwindow* window,
        float deltaTime
    );

    glm::mat4 getViewMatrix() const;

    glm::mat4 getProjectionMatrix(float aspectRatio) const;

    void processMouseMovement(
        float xpos,
        float ypos
    );

    void processMouseScroll(float yOffset);

    glm::vec3 getPosition() const;
};

#endif