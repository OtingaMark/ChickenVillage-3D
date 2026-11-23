#ifndef WINDOW_H
#define WINDOW_H

#include <GLFW/glfw3.h>
#include <string>

// Owns the GLFW window/context and wraps its input, clear and buffer-swap calls.
class Window
{
private:
    GLFWwindow* window;

    int width;
    int height;
    std::string title;

    bool glfwInitialized;

    static void framebufferSizeCallback(
        GLFWwindow* window,
        int width,
        int height
    );

public:
    Window(int width, int height, const std::string& title);

    ~Window();

    bool initialize();

    bool shouldClose() const;

    void processInput();

    void clear(float cinematicBrightness = 1.0f);

    void swapBuffers();

    void pollEvents();

    GLFWwindow* getNativeWindow() const;
};

#endif
