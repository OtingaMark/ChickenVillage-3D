
#include "graphics/Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>


// =============================================================
// PHASE 1: CAMERA INITIALISATION
// =============================================================

/*
The camera starts above and away from the village.

This provides a wider initial view of the environment,
instead of starting directly beside the farmhouse.
*/

Camera::Camera()
    : position(20.0f, 13.0f, 26.0f),
      front(-0.58f, -0.37f, -0.73f),
      up(0.0f, 1.0f, 0.0f),
      right(1.0f, 0.0f, 0.0f),
      worldUp(0.0f, 1.0f, 0.0f),

      // Initial viewing direction.
      yaw(-128.0f),
      pitch(-22.0f),

      // Camera movement settings.
      movementSpeed(7.0f),
      mouseSensitivity(0.1f),

      // Wider starting field of view.
      zoom(55.0f),

      lastMouseX(0.0f),
      lastMouseY(0.0f),
      firstMouse(true)
{
    updateCameraVectors();
}


// =============================================================
// PHASE 2: CONNECT CAMERA TO THE WINDOW
// =============================================================

/*
This function connects the camera to GLFW.

The mouse cursor is captured so that mouse movement
can control the viewing direction.
*/

void Camera::attachToWindow(GLFWwindow* window)
{
    glfwSetWindowUserPointer(window, this);

    // Capture the mouse cursor.
    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    // Register mouse movement callback.
    glfwSetCursorPosCallback(
        window,
        mouseCallback
    );

    // Register mouse scroll callback.
    glfwSetScrollCallback(
        window,
        scrollCallback
    );
}


// =============================================================
// PHASE 3: KEYBOARD CAMERA MOVEMENT
// =============================================================

/*
W - Move forward.
S - Move backward.
A - Move left.
D - Move right.
SPACE - Move upward.
LEFT CTRL - Move downward.

deltaTime ensures movement speed is consistent
even when the frame rate changes.
*/

void Camera::processKeyboard(
    GLFWwindow* window,
    float deltaTime
)
{
    float velocity =
        movementSpeed * deltaTime;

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

void Camera::setPose(const glm::vec3& newPosition, const glm::vec3& target)
{
    position = newPosition;
    const glm::vec3 direction = glm::normalize(target - position);
    yaw = glm::degrees(std::atan2(direction.z, direction.x));
    pitch = glm::degrees(std::asin(direction.y));
    updateCameraVectors();
}


// =============================================================
// PHASE 4: CAMERA VIEW AND PROJECTION
// =============================================================

/*
The view matrix determines what the camera sees.

The projection matrix determines how the 3D world
is displayed on the 2D screen.
*/

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(
        position,
        position + front,
        up
    );
}

glm::mat4 Camera::getProjectionMatrix(
    float aspectRatio
) const
{
    return glm::perspective(
        glm::radians(zoom),
        aspectRatio,
        0.1f,
        150.0f
    );
}


// =============================================================
// PHASE 5: MOUSE CAMERA ROTATION
// =============================================================

/*
Horizontal mouse movement changes yaw.

Vertical mouse movement changes pitch.

Together, these allow the user to look around
the village in any direction.
*/

void Camera::processMouseMovement(
    float xpos,
    float ypos
)
{
    // Initialise mouse position on the first movement.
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

    // Prevent the camera from flipping upside down.
    pitch = std::clamp(
        pitch,
        -89.0f,
        89.0f
    );

    updateCameraVectors();
}


// =============================================================
// PHASE 6: MOUSE SCROLL / CAMERA ZOOM
// =============================================================

/*
The mouse scroll wheel adjusts the field of view.

Smaller values zoom in.
Larger values zoom out.
*/

void Camera::processMouseScroll(float yOffset)
{
    zoom -= yOffset;

    zoom = std::clamp(
        zoom,
        20.0f,
        65.0f
    );
}


// =============================================================
// PHASE 7: UPDATE CAMERA DIRECTION VECTORS
// =============================================================

/*
Yaw and pitch are converted into a direction vector.

The direction vector is then used to calculate
the camera's front, right and up directions.
*/

void Camera::updateCameraVectors()
{
    glm::vec3 newFront;

    newFront.x =
        std::cos(glm::radians(yaw)) *
        std::cos(glm::radians(pitch));

    newFront.y =
        std::sin(glm::radians(pitch));

    newFront.z =
        std::sin(glm::radians(yaw)) *
        std::cos(glm::radians(pitch));

    front = glm::normalize(newFront);

    right = glm::normalize(
        glm::cross(front, worldUp)
    );

    up = glm::normalize(
        glm::cross(right, front)
    );
}


// =============================================================
// PHASE 8: GLFW MOUSE CALLBACKS
// =============================================================

/*
GLFW calls these functions automatically when
the mouse moves or the scroll wheel is used.
*/

void Camera::mouseCallback(
    GLFWwindow* window,
    double xpos,
    double ypos
)
{
    Camera* camera =
        static_cast<Camera*>(
            glfwGetWindowUserPointer(window)
        );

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
        static_cast<Camera*>(
            glfwGetWindowUserPointer(window)
        );

    if (camera != nullptr)
    {
        camera->processMouseScroll(
            static_cast<float>(yOffset)
        );
    }
}


// =============================================================
// PHASE 9: GET CAMERA POSITION
// =============================================================

glm::vec3 Camera::getPosition() const
{
    return position;
}
