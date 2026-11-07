
#include <iostream>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "objects/Building.h"
#include "objects/Road.h"
#include "objects/Tree.h"
#include "objects/Environment.h"
#include "objects/ChickenCoop.h"
#include "objects/RaceTrack.h"

namespace
{
    constexpr unsigned int SHADOW_WIDTH = 2048;
    constexpr unsigned int SHADOW_HEIGHT = 2048;

    // Main scene vertex shader.
    const char* vertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aColor;

        out vec3 vertexColor;
        out vec3 worldPosition;
        out vec4 lightSpacePosition;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        uniform mat4 lightSpaceMatrix;

        void main()
        {
            vec4 worldPos = model * vec4(aPos, 1.0);

            worldPosition = worldPos.xyz;
            vertexColor = aColor;

            lightSpacePosition = lightSpaceMatrix * worldPos;

            gl_Position = projection * view * worldPos;
        }
    )";

    // Main scene fragment shader.
    const char* fragmentShaderSource = R"(
        #version 330 core

        in vec3 vertexColor;
        in vec3 worldPosition;
        in vec4 lightSpacePosition;

        out vec4 FragColor;

        uniform sampler2D shadowMap;
        uniform vec3 lightDirection;

        float calculateShadow(vec4 position, vec3 normal)
        {
            // Transform light-space coordinates into texture coordinates.
            vec3 projected = position.xyz / position.w;
            projected = projected * 0.5 + 0.5;

            // Do not apply shadows outside the shadow map.
            if (projected.z > 1.0 ||
                projected.x < 0.0 || projected.x > 1.0 ||
                projected.y < 0.0 || projected.y > 1.0)
            {
                return 0.0;
            }

            // Reduce shadow acne using a surface-dependent bias.
            float bias = max(
                0.0015 * (1.0 - dot(normal, -lightDirection)),
                0.0004
            );

            vec2 texelSize = 1.0 / textureSize(shadowMap, 0);

            // Percentage-closer filtering softens shadow boundaries.
            float shadow = 0.0;

            for (int x = -1; x <= 1; ++x)
            {
                for (int y = -1; y <= 1; ++y)
                {
                    float closestDepth = texture(
                        shadowMap,
                        projected.xy + vec2(x, y) * texelSize
                    ).r;

                    shadow +=
                        projected.z - bias > closestDepth
                        ? 1.0
                        : 0.0;
                }
            }

            return shadow / 9.0;
        }

        void main()
        {
            // Calculate the surface normal from the geometry.
            vec3 normal = normalize(
                cross(
                    dFdx(worldPosition),
                    dFdy(worldPosition)
                )
            );

            if (!gl_FrontFacing)
                normal = -normal;

            // Keep horizontal surfaces facing upwards.
            if (abs(normal.y) > 0.7 && normal.y < 0.0)
                normal = -normal;

            vec3 lightDir = normalize(-lightDirection);

            // Calculate directional diffuse lighting.
            float diffuse = max(dot(normal, lightDir), 0.0);

            // Determine how much of the surface is shadowed.
            float shadow = calculateShadow(
                lightSpacePosition,
                normal
            );

            // Brighter ambient lighting keeps the village visible.
            const float ambientStrength = 0.62;

            // Softer direct sunlight.
            const float directStrength = 0.48;

            // Shadows retain 55% of the direct-light contribution.
            const float shadowStrength = 0.55;

            float shadowVisibility =
                1.0 - shadow * shadowStrength;

            float lighting =
                ambientStrength +
                directStrength * diffuse * shadowVisibility;

            // Avoid excessively dark or overexposed colours.
            lighting = clamp(lighting, 0.0, 1.10);

            vec3 finalColor = vertexColor * lighting;

            FragColor = vec4(finalColor, 1.0);
        }
    )";

    // Shadow-pass vertex shader.
    const char* depthVertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;

        uniform mat4 model;
        uniform mat4 lightSpaceMatrix;

        void main()
        {
            gl_Position =
                lightSpaceMatrix * model * vec4(aPos, 1.0);
        }
    )";

    // Depth-only fragment shader.
    const char* depthFragmentShaderSource = R"(
        #version 330 core

        void main()
        {
            // OpenGL automatically writes fragment depth.
        }
    )";

    // Update the viewport whenever the window is resized.
    void framebufferSizeCallback(
        GLFWwindow* window,
        int width,
        int height
    )
    {
        (void)window;
        glViewport(0, 0, width, height);
    }

    // Compile an individual shader.
    GLuint compileShader(
        GLenum type,
        const char* source
    )
    {
        GLuint shader = glCreateShader(type);

        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = GL_FALSE;

        glGetShaderiv(
            shader,
            GL_COMPILE_STATUS,
            &success
        );

        if (success != GL_TRUE)
        {
            char infoLog[1024] = {};

            glGetShaderInfoLog(
                shader,
                sizeof(infoLog),
                nullptr,
                infoLog
            );

            std::cerr << "Shader compilation failed:\n"
                      << infoLog << '\n';

            glDeleteShader(shader);
            return 0;
        }

        return shader;
    }

    // Compile and link a shader program.
    GLuint createProgram(
        const char* vertexSource,
        const char* fragmentSource
    )
    {
        GLuint vertexShader = compileShader(
            GL_VERTEX_SHADER,
            vertexSource
        );

        GLuint fragmentShader = compileShader(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );

        if (!vertexShader || !fragmentShader)
        {
            if (vertexShader)
                glDeleteShader(vertexShader);

            if (fragmentShader)
                glDeleteShader(fragmentShader);

            return 0;
        }

        GLuint program = glCreateProgram();

        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);

        glLinkProgram(program);

        GLint success = GL_FALSE;

        glGetProgramiv(
            program,
            GL_LINK_STATUS,
            &success
        );

        if (success != GL_TRUE)
        {
            char infoLog[1024] = {};

            glGetProgramInfoLog(
                program,
                sizeof(infoLog),
                nullptr,
                infoLog
            );

            std::cerr << "Shader linking failed:\n"
                      << infoLog << '\n';

            glDeleteProgram(program);
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);

            return 0;
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return program;
    }

    // Create the depth texture and framebuffer for shadow mapping.
    bool createShadowMap(
        GLuint& framebuffer,
        GLuint& depthTexture
    )
    {
        glGenFramebuffers(1, &framebuffer);
        glGenTextures(1, &depthTexture);

        glBindTexture(GL_TEXTURE_2D, depthTexture);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_DEPTH_COMPONENT24,
            SHADOW_WIDTH,
            SHADOW_HEIGHT,
            0,
            GL_DEPTH_COMPONENT,
            GL_FLOAT,
            nullptr
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MIN_FILTER,
            GL_NEAREST
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MAG_FILTER,
            GL_NEAREST
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_S,
            GL_CLAMP_TO_BORDER
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_T,
            GL_CLAMP_TO_BORDER
        );

        const float borderColor[] = {
            1.0f, 1.0f, 1.0f, 1.0f
        };

        glTexParameterfv(
            GL_TEXTURE_2D,
            GL_TEXTURE_BORDER_COLOR,
            borderColor
        );

        glBindFramebuffer(
            GL_FRAMEBUFFER,
            framebuffer
        );

        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_2D,
            depthTexture,
            0
        );

        // This framebuffer stores depth only.
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        const bool complete =
            glCheckFramebufferStatus(GL_FRAMEBUFFER)
            == GL_FRAMEBUFFER_COMPLETE;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        if (!complete)
        {
            std::cerr << "Shadow framebuffer creation failed.\n";
            return false;
        }

        return true;
    }
}

int main()
{
    // Force GLFW to use X11 in the WSL environment.
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW.\n";
        return -1;
    }

    // Request an OpenGL 3.3 Core Profile context.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        1200,
        800,
        "Chicken Village - Environment",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(
        window,
        framebufferSizeCallback
    );

    // Enable vertical synchronization.
    glfwSwapInterval(1);

    // Initialize GLEW after creating the OpenGL context.
    glewExperimental = GL_TRUE;

    const GLenum glewStatus = glewInit();

    if (glewStatus != GLEW_OK)
    {
        std::cerr << "GLEW initialization failed: "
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

    glEnable(GL_DEPTH_TEST);

    // Keep face culling disabled for existing environment meshes.
    glDisable(GL_CULL_FACE);

    // Create the scene and depth shader programs.
    const GLuint sceneProgram = createProgram(
        vertexShaderSource,
        fragmentShaderSource
    );

    const GLuint depthProgram = createProgram(
        depthVertexShaderSource,
        depthFragmentShaderSource
    );

    if (!sceneProgram || !depthProgram)
    {
        if (sceneProgram)
            glDeleteProgram(sceneProgram);

        if (depthProgram)
            glDeleteProgram(depthProgram);

        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Set up the shadow framebuffer and depth texture.
    GLuint shadowFramebuffer = 0;
    GLuint shadowTexture = 0;

    if (!createShadowMap(shadowFramebuffer, shadowTexture))
    {
        glDeleteProgram(sceneProgram);
        glDeleteProgram(depthProgram);

        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    {
        // -------------------------------------------------
        // ENVIRONMENT OBJECTS
        // -------------------------------------------------

        Environment environment;

        Road road;

        Building farmhouse(
            glm::vec3(0.0f, 0.0f, 0.0f)
        );

        ChickenCoop chickenCoop(
            glm::vec3(-8.0f, 0.0f, -4.5f)
        );

        RaceTrack raceTrack;

        std::vector<Tree> trees;

        // Trees on the left side of the village.
        trees.emplace_back(
            glm::vec3(-20.0f, 0.0f, 1.0f),
            1.15f,
            0
        );

        trees.emplace_back(
            glm::vec3(-20.0f, 0.0f, 13.0f),
            1.20f,
            1
        );

        // Trees on the right side of the village.
        trees.emplace_back(
            glm::vec3(14.0f, 0.0f, 2.0f),
            1.05f,
            2
        );

        trees.emplace_back(
            glm::vec3(11.0f, 0.0f, 10.0f),
            0.90f,
            1
        );

        // Trees behind the racing area.
        trees.emplace_back(
            glm::vec3(-17.0f, 0.0f, -25.0f),
            1.30f,
            0
        );

        trees.emplace_back(
            glm::vec3(17.0f, 0.0f, -25.0f),
            1.20f,
            2
        );

        // Draw all environment objects using the active shader.
        auto drawScene = [&](GLuint program)
        {
            environment.draw(program);
            road.draw(program);
            raceTrack.draw(program);
            chickenCoop.draw(program);

            for (const Tree& tree : trees)
            {
                tree.draw(program);
            }

            farmhouse.draw(program);
        };

        // -------------------------------------------------
        // CAMERA
        // -------------------------------------------------

        const glm::vec3 cameraPosition(
            20.0f,
            16.0f,
            27.0f
        );

        const glm::vec3 cameraTarget(
            0.0f,
            0.5f,
            -8.0f
        );

        const glm::mat4 view = glm::lookAt(
            cameraPosition,
            cameraTarget,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // -------------------------------------------------
        // DAYLIGHT AND SHADOW CONFIGURATION
        // -------------------------------------------------

        // Higher light position produces shorter, more natural shadows.
        const glm::vec3 lightPosition(
            -15.0f,
            55.0f,
            12.0f
        );

        const glm::vec3 lightTarget(
            0.0f,
            0.0f,
            -5.0f
        );

        const glm::vec3 lightDirection =
            glm::normalize(lightTarget - lightPosition);

        const glm::mat4 lightView = glm::lookAt(
            lightPosition,
            lightTarget,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        const glm::mat4 lightProjection = glm::ortho(
            -45.0f,
            45.0f,
            -45.0f,
            45.0f,
            1.0f,
            120.0f
        );

        const glm::mat4 lightSpaceMatrix =
            lightProjection * lightView;

        // Cache shader uniform locations.
        const GLint viewLocation =
            glGetUniformLocation(sceneProgram, "view");

        const GLint projectionLocation =
            glGetUniformLocation(sceneProgram, "projection");

        const GLint lightSpaceLocation =
            glGetUniformLocation(
                sceneProgram,
                "lightSpaceMatrix"
            );

        const GLint lightDirectionLocation =
            glGetUniformLocation(
                sceneProgram,
                "lightDirection"
            );

        const GLint shadowMapLocation =
            glGetUniformLocation(
                sceneProgram,
                "shadowMap"
            );

        const GLint depthLightSpaceLocation =
            glGetUniformLocation(
                depthProgram,
                "lightSpaceMatrix"
            );

        // Use texture unit zero for the shadow map.
        glUseProgram(sceneProgram);

        glUniform1i(shadowMapLocation, 0);

        // -------------------------------------------------
        // MAIN RENDERING LOOP
        // -------------------------------------------------

        while (!glfwWindowShouldClose(window))
        {
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            {
                glfwSetWindowShouldClose(window, true);
            }

            int width = 0;
            int height = 0;

            glfwGetFramebufferSize(
                window,
                &width,
                &height
            );

            if (width == 0 || height == 0)
            {
                glfwPollEvents();
                continue;
            }

            // =============================================
            // PASS 1: GENERATE THE SHADOW MAP
            // =============================================

            glViewport(
                0,
                0,
                SHADOW_WIDTH,
                SHADOW_HEIGHT
            );

            glBindFramebuffer(
                GL_FRAMEBUFFER,
                shadowFramebuffer
            );

            glClear(GL_DEPTH_BUFFER_BIT);

            // Reduce depth artefacts on surfaces.
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(2.0f, 4.0f);

            glUseProgram(depthProgram);

            glUniformMatrix4fv(
                depthLightSpaceLocation,
                1,
                GL_FALSE,
                glm::value_ptr(lightSpaceMatrix)
            );

            drawScene(depthProgram);

            glDisable(GL_POLYGON_OFFSET_FILL);

            glBindFramebuffer(
                GL_FRAMEBUFFER,
                0
            );

            // =============================================
            // PASS 2: RENDER THE VISIBLE VILLAGE
            // =============================================

            glViewport(0, 0, width, height);

            // Clear the scene using a bright daytime sky colour.
            glClearColor(
                0.53f,
                0.78f,
                0.94f,
                1.0f
            );

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT
            );

            const glm::mat4 projection = glm::perspective(
                glm::radians(50.0f),
                static_cast<float>(width) /
                    static_cast<float>(height),
                0.1f,
                180.0f
            );

            glUseProgram(sceneProgram);

            glUniformMatrix4fv(
                viewLocation,
                1,
                GL_FALSE,
                glm::value_ptr(view)
            );

            glUniformMatrix4fv(
                projectionLocation,
                1,
                GL_FALSE,
                glm::value_ptr(projection)
            );

            glUniformMatrix4fv(
                lightSpaceLocation,
                1,
                GL_FALSE,
                glm::value_ptr(lightSpaceMatrix)
            );

            glUniform3fv(
                lightDirectionLocation,
                1,
                glm::value_ptr(lightDirection)
            );

            // Bind the shadow depth texture.
            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_2D,
                shadowTexture
            );

            // Render the complete environment.
            drawScene(sceneProgram);

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    // -------------------------------------------------
    // CLEAN UP OPENGL RESOURCES
    // -------------------------------------------------

    glDeleteFramebuffers(1, &shadowFramebuffer);
    glDeleteTextures(1, &shadowTexture);

    glDeleteProgram(sceneProgram);
    glDeleteProgram(depthProgram);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
