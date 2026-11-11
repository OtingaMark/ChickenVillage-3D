#include "graphics/Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

Camera::Camera()
    : position(2.0f, 2.0f, 3.0f),
      front(-0.485f, -0.485f, -0.728f),
      up(0.0f, 1.0f, 0.0f),
      right(1.0f, 0.0f, 0.0f),
      worldUp(0.0f, 1.0f, 0.0f),
      yaw(-123.7f),
      pitch(-29.0f),
      movementSpeed(3.0f),
      mouseSensitivity(0.1f),
      zoom(45.0f),
      lastMouseX(0.0f),
      lastMouseY(0.0f),
      firstMouse(true)
{
    updateCameraVectors();
}

void Camera::attachToWindow(GLFWwindow* window)
{
    // Store this Camera object inside the GLFW window
    glfwSetWindowUserPointer(window, this);

    // Capture mouse cursor
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Register mouse movement callback
    glfwSetCursorPosCallback(window, mouseCallback);

    // Register mouse scroll callback
    glfwSetScrollCallback(window, scrollCallback);
}

void Camera::processKeyboard(
    GLFWwindow* window,
    float deltaTime
)
{
    float velocity = movementSpeed * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        position += front * velocity;
    }

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        position -= front * velocity;
    }

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        position -= right * velocity;
    }

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        position += right * velocity;
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        position += worldUp * velocity;
    }

    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
    {
        position -= worldUp * velocity;
    }
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(
        position,
        position + front,
        up
    );
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const
{
    return glm::perspective(
        glm::radians(zoom),
        aspectRatio,
        0.1f,
        100.0f
    );
}

void Camera::processMouseMovement(
    float xpos,
    float ypos
)
{
    if (firstMouse)
    {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouse = false;
        return;
    }

    float xOffset = xpos - lastMouseX;
    float yOffset = lastMouseY - ypos;

    lastMouseX = xpos;
    lastMouseY = ypos;

    xOffset *= mouseSensitivity;
    yOffset *= mouseSensitivity;

    yaw += xOffset;
    pitch += yOffset;

    // Prevent the camera from flipping upside down
    pitch = std::clamp(pitch, -89.0f, 89.0f);

    updateCameraVectors();
}

void Camera::processMouseScroll(float yOffset)
{
    zoom -= yOffset;

    zoom = std::clamp(zoom, 1.0f, 60.0f);
}

void Camera::updateCameraVectors()
{
    glm::vec3 newFront;

    newFront.x = std::cos(glm::radians(yaw)) *
                 std::cos(glm::radians(pitch));

    newFront.y = std::sin(glm::radians(pitch));

    newFront.z = std::sin(glm::radians(yaw)) *
                 std::cos(glm::radians(pitch));

    front = glm::normalize(newFront);

    right = glm::normalize(
        glm::cross(front, worldUp)
    );

    up = glm::normalize(
        glm::cross(right, front)
    );
}

void Camera::mouseCallback(
    GLFWwindow* window,
    double xpos,
    double ypos
)
{
    Camera* camera =
        static_cast<Camera*>(glfwGetWindowUserPointer(window));

    if (camera != nullptr)
    {
        camera->processMouseMovement(
            static_cast<float>(xpos),
            static_cast<float>(ypos)
        );
    }
}

void Camera::scrollCallback(
    GLFWwindow* window,
    double,
    double yOffset
)
{
    Camera* camera =
        static_cast<Camera*>(glfwGetWindowUserPointer(window));

    if (camera != nullptr)
    {
        camera->processMouseScroll(
            static_cast<float>(yOffset)
        );
    }
}

glm::vec3 Camera::getPosition() const
{
    return position;
}