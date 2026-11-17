#include <GL/glew.h>
#include "core/Window.h"

#include <algorithm>
#include <iostream>

Window::Window(
    int width,
    int height,
    const std::string& title
)
    : window(nullptr),
      width(width),
      height(height),
      title(title),
      glfwInitialized(false)
{
}

Window::~Window()
{
    if (window != nullptr)
    {
        glfwDestroyWindow(window);
        window = nullptr;
    }

    if (glfwInitialized)
    {
        glfwTerminate();
    }
}

bool Window::initialize()
{
    // Initialise GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return false;
    }

    glfwInitialized = true;

    // Request OpenGL 3.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create the window
    window = glfwCreateWindow(
        width,
        height,
        title.c_str(),
        nullptr,
        nullptr
    );

    if (window == nullptr)
    {
        std::cerr << "Failed to create GLFW window\n";
        return false;
    }

    // Make the OpenGL context current
    glfwMakeContextCurrent(window);

    // Enable vertical synchronization
    glfwSwapInterval(1);

    // Initialise GLEW
    glewExperimental = GL_TRUE;

    GLenum status = glewInit();

    if (status != GLEW_OK)
    {
        std::cerr << "GLEW initialization failed: "
                  << glewGetErrorString(status)
                  << '\n';

        return false;
    }

    // Display OpenGL information
    std::cout << "OpenGL Version: "
              << glGetString(GL_VERSION)
              << '\n';

    std::cout << "OpenGL Renderer: "
              << glGetString(GL_RENDERER)
              << '\n';

    // Handle window resizing
    glfwSetFramebufferSizeCallback(
        window,
        framebufferSizeCallback
    );

    glViewport(0, 0, width, height);

    return true;
}

void Window::framebufferSizeCallback(
    GLFWwindow*,
    int width,
    int height
)
{
    glViewport(0, 0, width, height);
}

bool Window::shouldClose() const
{
    return glfwWindowShouldClose(window);
}

void Window::processInput()
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }
}

void Window::clear(float cinematicBrightness)
{
    cinematicBrightness = std::clamp(cinematicBrightness,0.0f,1.0f);
    glClearColor(0.08f*cinematicBrightness,
                 0.10f*cinematicBrightness,
                 0.16f*cinematicBrightness,1.0f);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );
}

void Window::swapBuffers()
{
    glfwSwapBuffers(window);
}

void Window::pollEvents()
{
    glfwPollEvents();
}

GLFWwindow* Window::getNativeWindow() const
{
    return window;
}
