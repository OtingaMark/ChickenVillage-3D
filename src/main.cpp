
#include <iostream>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Vertex Shader
const char* vertexShaderSource = R"(
#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 vertexColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model
                  * vec4(aPos, 1.0);

    vertexColor = aColor;
}
)";

// Fragment Shader
const char* fragmentShaderSource = R"(
#version 330 core

in vec3 vertexColor;
out vec4 FragColor;

void main()
{
    FragColor = vec4(vertexColor, 1.0);
}
)";

// Compile a shader
GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation error:\n"
                  << infoLog << '\n';
    }

    return shader;
}

// Create and link the shader program
GLuint createShaderProgram()
{
    GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexShaderSource);

    GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    GLuint shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    GLint success;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);

    if (!success)
    {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader linking error:\n"
                  << infoLog << '\n';
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

int main()
{
    // Force GLFW to use X11 instead of Wayland
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

    // 1. Initialize GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 2. Create the window
    GLFWwindow* window = glfwCreateWindow(
        1000, 700, "Chicken Village - 3D Cube", nullptr, nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    const GLubyte* version = glGetString(GL_VERSION);

if (version == nullptr)
{
    std::cerr << "OpenGL context is not available\n";
}
else
{
    std::cout << "OpenGL context: " << version << '\n';
}


// 3. Initialize GLEW
glewExperimental = GL_TRUE;

GLenum glewStatus = glewInit();

if (glewStatus != GLEW_OK)
{
    std::cerr << "GLEW initialization failed.\n";

    std::cerr << "Error code: "
              << static_cast<unsigned int>(glewStatus)
              << '\n';

    std::cerr << "Error description: "
              << glewGetErrorString(glewStatus)
              << '\n';

    glfwDestroyWindow(window);
    glfwTerminate();
    return -1;
}

std::cout << "OpenGL Version: "
          << glGetString(GL_VERSION) << '\n';

std::cout << "OpenGL Renderer: "
          << glGetString(GL_RENDERER) << '\n';


    // 4. Enable depth testing
    glEnable(GL_DEPTH_TEST);

    // 5. Define cube vertices
    // Each vertex has position (x,y,z) and colour (r,g,b).

    float vertices[] = {
        // Front face - red
        -0.5f,-0.5f, 0.5f,  1,0,0,
         0.5f,-0.5f, 0.5f,  1,0,0,
         0.5f, 0.5f, 0.5f,  1,0,0,
        -0.5f, 0.5f, 0.5f,  1,0,0,

        // Back face - green
        -0.5f,-0.5f,-0.5f,  0,1,0,
         0.5f,-0.5f,-0.5f,  0,1,0,
         0.5f, 0.5f,-0.5f,  0,1,0,
        -0.5f, 0.5f,-0.5f,  0,1,0,

        // Left face - blue
        -0.5f,-0.5f,-0.5f,  0,0,1,
        -0.5f,-0.5f, 0.5f,  0,0,1,
        -0.5f, 0.5f, 0.5f,  0,0,1,
        -0.5f, 0.5f,-0.5f,  0,0,1,

        // Right face - yellow
         0.5f,-0.5f,-0.5f,  1,1,0,
         0.5f,-0.5f, 0.5f,  1,1,0,
         0.5f, 0.5f, 0.5f,  1,1,0,
         0.5f, 0.5f,-0.5f,  1,1,0,

        // Top face - purple
        -0.5f, 0.5f,-0.5f,  1,0,1,
         0.5f, 0.5f,-0.5f,  1,0,1,
         0.5f, 0.5f, 0.5f,  1,0,1,
        -0.5f, 0.5f, 0.5f,  1,0,1,

        // Bottom face - cyan
        -0.5f,-0.5f,-0.5f,  0,1,1,
         0.5f,-0.5f,-0.5f,  0,1,1,
         0.5f,-0.5f, 0.5f,  0,1,1,
        -0.5f,-0.5f, 0.5f,  0,1,1
    };

    // 6 faces, 2 triangles per face
    unsigned int indices[] = {
         0,1,2,  2,3,0,
         4,5,6,  6,7,4,
         8,9,10, 10,11,8,
        12,13,14, 14,15,12,
        16,17,18, 18,19,16,
        20,21,22, 22,23,20
    };

    // 6. Create VAO, VBO and EBO
    GLuint VAO, VBO, EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER, sizeof(vertices),
        vertices, GL_STATIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER, sizeof(indices),
        indices, GL_STATIC_DRAW
    );

    // Position attribute
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), (void*)0
    );
    glEnableVertexAttribArray(0);

    // Colour attribute
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float),
        (void*)(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    // 7. Create shader program
    GLuint shaderProgram = createShaderProgram();

    // 8. Create transformation matrices
    glm::mat4 view = glm::lookAt(
        glm::vec3(2.0f, 2.0f, 3.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        1000.0f / 700.0f,
        0.1f,
        100.0f
    );

    GLint modelLocation =
        glGetUniformLocation(shaderProgram, "model");

    GLint viewLocation =
        glGetUniformLocation(shaderProgram, "view");

    GLint projectionLocation =
        glGetUniformLocation(shaderProgram, "projection");

    // 9. Main render loop
    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
        }

        glClearColor(0.08f, 0.10f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float time = static_cast<float>(glfwGetTime());

        // Rotate cube continuously
        glm::mat4 model = glm::mat4(1.0f);

        model = glm::rotate(
            model,
            time,
            glm::vec3(0.5f, 1.0f, 0.0f)
        );

        // Send matrices to the shader
        glUseProgram(shaderProgram);

        glUniformMatrix4fv(
            modelLocation, 1, GL_FALSE,
            glm::value_ptr(model)
        );

        glUniformMatrix4fv(
            viewLocation, 1, GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            projectionLocation, 1, GL_FALSE,
            glm::value_ptr(projection)
        );

        // Draw the cube
        glBindVertexArray(VAO);

        glDrawElements(
            GL_TRIANGLES, 36,
            GL_UNSIGNED_INT, 0
        );

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 10. Clean up
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
