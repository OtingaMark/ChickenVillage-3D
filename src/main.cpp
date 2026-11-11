
#include <iostream>
#include <vector>
 #include "objects/Chicken.h"
 #include "graphics/ModelLoader.h"

// OpenGL and window management libraries
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// GLM libraries for 3D mathematics and transformations
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "objects/Building.h"
#include "objects/Road.h"
#include "objects/Tree.h"
#include "objects/Environment.h"
#include "objects/ChickenCoop.h"
#include "objects/RaceTrack.h"

namespace
{
    // Shadow-map resolution. Keep this moderate for WSL software rendering.
    constexpr GLuint SHADOW_WIDTH = 2048;
    constexpr GLuint SHADOW_HEIGHT = 2048;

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

    // Main scene fragment shader with directional lighting and soft shadows.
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
            vec3 projected = position.xyz / position.w;
            projected = projected * 0.5 + 0.5;

            // Ignore fragments outside the shadow-map area.
            if (projected.z < 0.0 || projected.z > 1.0 ||
                projected.x < 0.0 || projected.x > 1.0 ||
                projected.y < 0.0 || projected.y > 1.0)
            {
                return 0.0;
            }

            float normalLightAngle =
                max(dot(normal, -lightDirection), 0.0);

            // A small bias helps prevent shadow acne.
            float bias = max(
                0.0018 * (1.0 - normalLightAngle),
                0.00045
            );

            vec2 texelSize = 1.0 / textureSize(shadowMap, 0);

            // Percentage-closer filtering softens shadow edges.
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
                        projected.z - bias > closestDepth ? 1.0 : 0.0;
                }
            }

            return shadow / 9.0;
        }

        void main()
        {
            // Derive a normal from the rendered surface.
            vec3 normal = normalize(
                cross(
                    dFdx(worldPosition),
                    dFdy(worldPosition)
                )
            );

            if (!gl_FrontFacing)
            {
                normal = -normal;
            }

            // Keep ground surfaces facing upwards.
            if (abs(normal.y) > 0.7 && normal.y < 0.0)
            {
                normal = -normal;
            }

            vec3 lightDir = normalize(-lightDirection);

            float diffuse = max(dot(normal, lightDir), 0.0);
            float shadow = calculateShadow(lightSpacePosition, normal);

            // Balanced ambient and directional daylight.
            const float ambientStrength = 0.68;
            const float directStrength = 0.38;
            const float shadowStrength = 0.45;

            float shadowVisibility = 1.0 - shadow * shadowStrength;

            float lighting =
                ambientStrength +
                directStrength * diffuse * shadowVisibility;

            lighting = clamp(lighting, 0.0, 1.08);

            FragColor = vec4(vertexColor * lighting, 1.0);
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
            // OpenGL writes the fragment depth automatically.
        }
    )";

    // Keep the viewport correct when the window is resized.
    void framebufferSizeCallback(
        GLFWwindow* window,
        int width,
        int height)
    {
        (void)window;
        glViewport(0, 0, width, height);
    }

    // Compile one shader and report any compilation errors.
    GLuint compileShader(GLenum type, const char* source)
    {
        GLuint shader = glCreateShader(type);

        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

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

    // Compile and link a vertex and fragment shader into a program.
    GLuint createProgram(
        const char* vertexSource,
        const char* fragmentSource)
    {
        GLuint vertexShader =
            compileShader(GL_VERTEX_SHADER, vertexSource);

        GLuint fragmentShader =
            compileShader(GL_FRAGMENT_SHADER, fragmentSource);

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
        glGetProgramiv(program, GL_LINK_STATUS, &success);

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

    // Create a depth texture and framebuffer for shadow mapping.
    bool createShadowMap(
        GLuint& framebuffer,
        GLuint& depthTexture)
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

        const GLfloat borderColor[] = {
            1.0f, 1.0f, 1.0f, 1.0f
        };

        glTexParameterfv(
            GL_TEXTURE_2D,
            GL_TEXTURE_BORDER_COLOR,
            borderColor
        );

        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_2D,
            depthTexture,
            0
        );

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

            glDeleteFramebuffers(1, &framebuffer);
            glDeleteTextures(1, &depthTexture);

            framebuffer = 0;
            depthTexture = 0;

            return false;
        }

        return true;
    }
// Our project modules
#include "core/Window.h"
#include "core/Shader.h"
#include "graphics/Camera.h"
#include "graphics/Mesh.h"

// ======================================================
// VERTEX SHADER
// Processes each vertex and passes its information
// to the fragment shader for lighting calculations.
// ======================================================

const char* vertexShaderSource = R"(
#version 330 core

// Vertex attributes stored in our Mesh objects
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec3 aNormal;

// Information passed to the fragment shader
out vec3 FragPos;
out vec3 Normal;
out vec3 vertexColor;

// Transformation matrices
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    // Transform the vertex position into world coordinates
    vec4 worldPosition = model * vec4(aPos, 1.0);

    FragPos = worldPosition.xyz;

    // Transform the normal correctly when the object rotates
    Normal = mat3(transpose(inverse(model))) * aNormal;

    // Pass the original vertex colour to the fragment shader
    vertexColor = aColor;

    // Calculate the final position of the vertex on screen
    gl_Position = projection * view * worldPosition;
}
)";

// ======================================================
// FRAGMENT SHADER
// Calculates how light interacts with the cube's surfaces.
//
// We use the Phong lighting model:
// 1. Ambient lighting
// 2. Diffuse lighting
// 3. Specular lighting
// ======================================================

const char* fragmentShaderSource = R"(
#version 330 core

// Information received from the vertex shader
in vec3 FragPos;
in vec3 Normal;
in vec3 vertexColor;

out vec4 FragColor;

// Light properties
uniform vec3 lightPos;
uniform vec3 lightColor;

// Camera position
uniform vec3 viewPos;

// Lighting intensity controls
uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

void main()
{
    // Normalize the surface normal for accurate calculations
    vec3 norm = normalize(Normal);

    // Calculate the direction from the surface to the light
    vec3 lightDirection = normalize(lightPos - FragPos);

    // Calculate the direction from the surface to the camera
    vec3 viewDirection = normalize(viewPos - FragPos);

    // --------------------------------------------------
    // 1. AMBIENT LIGHTING
    // Provides general illumination to every surface.
    // This prevents surfaces from becoming completely dark.
    // --------------------------------------------------

    vec3 ambient = ambientStrength * lightColor;

    // --------------------------------------------------
    // 2. DIFFUSE LIGHTING
    // Surfaces facing the light receive more illumination.
    // Surfaces facing away receive less illumination.
    // --------------------------------------------------

    float diffuseFactor = max(
        dot(norm, lightDirection),
        0.0
    );

    vec3 diffuse = diffuseFactor * lightColor;

    // --------------------------------------------------
    // 3. SPECULAR LIGHTING
    // Creates highlights where light reflects towards
    // the camera, giving surfaces a more realistic look.
    // --------------------------------------------------

    vec3 reflectionDirection = reflect(
        -lightDirection,
        norm
    );

    float specularFactor = pow(
        max(dot(viewDirection, reflectionDirection), 0.0),
        shininess
    );

    vec3 specular = specularStrength *
                    specularFactor *
                    lightColor;

    // --------------------------------------------------
    // 4. COMBINE THE LIGHTING COMPONENTS
    // Preserve the original object colours while adding
    // lighting and highlights.
    // --------------------------------------------------

    vec3 result =
        (ambient + diffuse) * vertexColor
        + specular;

    // Keep the final colour within the displayable range
    result = clamp(result, 0.0, 1.0);

    FragColor = vec4(result, 1.0);
}
)";

// ======================================================
// MAIN APPLICATION
// Creates the window, camera, shader, mesh and lighting.
// ======================================================

int main()
{
    // Print detailed GLFW errors to help diagnose initialization failures.
    glfwSetErrorCallback(
        [](int error, const char* description)
        {
            std::cerr << "GLFW Error " << error
                      << ": " << description << '\n';
        }
    );

    // Let GLFW select the native platform (Win32 on Windows).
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
    // --------------------------------------------------
    // 1. CREATE THE APPLICATION WINDOW
    // --------------------------------------------------

    Window window(
        1000,
        700,
        "Chicken Village - Lighting Test"
    );

    // Stop if the window or OpenGL initialization fails
    if (!window.initialize())
    {
        std::cerr << "Failed to initialize application window.\n";
        return -1;
    }

    // Enable depth testing so closer surfaces hide
    // surfaces that are behind them.
    glEnable(GL_DEPTH_TEST);

    // --------------------------------------------------
    // 2. CREATE THE SHADER PROGRAM
    // --------------------------------------------------

    Shader shader(
        vertexShaderSource,
        fragmentShaderSource
    );

    // Check whether both shaders compiled and linked
    if (!shader.isValid())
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
                  << glewGetErrorString(glewStatus) << '\n';

        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL Version: "
              << glGetString(GL_VERSION) << '\n';

    std::cout << "OpenGL Renderer: "
              << glGetString(GL_RENDERER) << '\n';

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    // Create the visible-scene and shadow-depth shader programs.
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

    // Create the framebuffer and texture used for shadows.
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

        // Draw every environment object using the supplied shader.
        // The same function is used for the shadow pass and visible pass.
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

        // This framing keeps the farmhouse, coop and race track
        // visible together while reducing unnecessary sky space.
        const glm::vec3 cameraPosition(
            23.0f,
            19.0f,
            30.0f
        );

        const glm::vec3 cameraTarget(
            0.0f,
            0.4f,
            -7.5f
        );

        const glm::mat4 view = glm::lookAt(
            cameraPosition,
            cameraTarget,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // -------------------------------------------------
        // DAYLIGHT AND SHADOW CONFIGURATION
        // -------------------------------------------------

        // A high directional light creates consistent daylight.
        const glm::vec3 lightPosition(
            -22.0f,
            48.0f,
            18.0f
        );

        const glm::vec3 lightTarget(
            0.0f,
            0.0f,
            -7.0f
        );

        const glm::vec3 lightDirection =
            glm::normalize(lightTarget - lightPosition);

        const glm::mat4 lightView = glm::lookAt(
            lightPosition,
            lightTarget,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // Cover the village, track and surrounding trees.
        const glm::mat4 lightProjection = glm::ortho(
            -39.0f,
            39.0f,
            -39.0f,
            39.0f,
            1.0f,
            115.0f
        );

        const glm::mat4 lightSpaceMatrix =
            lightProjection * lightView;

        // Cache shader uniform locations.
        const GLint viewLocation =
            glGetUniformLocation(sceneProgram, "view");

        const GLint projectionLocation =
            glGetUniformLocation(sceneProgram, "projection");

        const GLint lightSpaceLocation =
            glGetUniformLocation(sceneProgram, "lightSpaceMatrix");

        const GLint lightDirectionLocation =
            glGetUniformLocation(sceneProgram, "lightDirection");

        const GLint shadowMapLocation =
            glGetUniformLocation(sceneProgram, "shadowMap");

        const GLint depthLightSpaceLocation =
            glGetUniformLocation(depthProgram, "lightSpaceMatrix");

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

            // Avoid rendering when the window is minimized.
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

            // Reduce depth artefacts on shadow-casting surfaces.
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

            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // =============================================
            // PASS 2: RENDER THE VISIBLE VILLAGE
            // =============================================

            glViewport(0, 0, width, height);

            // Clear with a bright daytime sky colour.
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
                glm::radians(44.0f),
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
        std::cerr << "Failed to create shader program.\n";
        return -1;
    }

    // --------------------------------------------------
    // 3. CREATE THE CAMERA
    // --------------------------------------------------

    Camera camera;

    // Attach mouse controls to the application window
    camera.attachToWindow(window.getNativeWindow());

    // --------------------------------------------------
    // 4. DEFINE THE CUBE VERTICES
    //
    // Each vertex contains:
    // Position: X, Y, Z
    // Colour:   Red, Green, Blue
    // Normal:   X, Y, Z
    //
    // Each cube face has its own vertices so that
    // its surface normal is correct for lighting.
    // --------------------------------------------------

    std::vector<Vertex> vertices = {

        // FRONT FACE - RED
        // Normal points towards positive Z.
        {{-0.5f,-0.5f, 0.5f}, {1,0,0}, {0,0,1}},
        {{ 0.5f,-0.5f, 0.5f}, {1,0,0}, {0,0,1}},
        {{ 0.5f, 0.5f, 0.5f}, {1,0,0}, {0,0,1}},
        {{-0.5f, 0.5f, 0.5f}, {1,0,0}, {0,0,1}},

        // BACK FACE - GREEN
        // Normal points towards negative Z.
        {{-0.5f,-0.5f,-0.5f}, {0,1,0}, {0,0,-1}},
        {{ 0.5f,-0.5f,-0.5f}, {0,1,0}, {0,0,-1}},
        {{ 0.5f, 0.5f,-0.5f}, {0,1,0}, {0,0,-1}},
        {{-0.5f, 0.5f,-0.5f}, {0,1,0}, {0,0,-1}},

        // LEFT FACE - BLUE
        // Normal points towards negative X.
        {{-0.5f,-0.5f,-0.5f}, {0,0,1}, {-1,0,0}},
        {{-0.5f,-0.5f, 0.5f}, {0,0,1}, {-1,0,0}},
        {{-0.5f, 0.5f, 0.5f}, {0,0,1}, {-1,0,0}},
        {{-0.5f, 0.5f,-0.5f}, {0,0,1}, {-1,0,0}},

        // RIGHT FACE - YELLOW
        // Normal points towards positive X.
        {{ 0.5f,-0.5f,-0.5f}, {1,1,0}, {1,0,0}},
        {{ 0.5f,-0.5f, 0.5f}, {1,1,0}, {1,0,0}},
        {{ 0.5f, 0.5f, 0.5f}, {1,1,0}, {1,0,0}},
        {{ 0.5f, 0.5f,-0.5f}, {1,1,0}, {1,0,0}},

        // TOP FACE - PURPLE
        // Normal points upwards along positive Y.
        {{-0.5f, 0.5f,-0.5f}, {1,0,1}, {0,1,0}},
        {{ 0.5f, 0.5f,-0.5f}, {1,0,1}, {0,1,0}},
        {{ 0.5f, 0.5f, 0.5f}, {1,0,1}, {0,1,0}},
        {{-0.5f, 0.5f, 0.5f}, {1,0,1}, {0,1,0}},

        // BOTTOM FACE - CYAN
        // Normal points downwards along negative Y.
        {{-0.5f,-0.5f,-0.5f}, {0,1,1}, {0,-1,0}},
        {{ 0.5f,-0.5f,-0.5f}, {0,1,1}, {0,-1,0}},
        {{ 0.5f,-0.5f, 0.5f}, {0,1,1}, {0,-1,0}},
        {{-0.5f,-0.5f, 0.5f}, {0,1,1}, {0,-1,0}}
    };

    // --------------------------------------------------
    // 5. DEFINE THE CUBE TRIANGLES
    //
    // Each face contains two triangles.
    // Six faces therefore require twelve triangles.
    // --------------------------------------------------

    std::vector<unsigned int> indices = {

         0,1,2,  2,3,0,       // Front
         4,5,6,  6,7,4,       // Back
         8,9,10, 10,11,8,     // Left
        12,13,14, 14,15,12,   // Right
        16,17,18, 18,19,16,   // Top
        20,21,22, 22,23,20    // Bottom
    };

    // --------------------------------------------------
    // 6. LOAD THE BIRD MODELS
    // Use the cube geometry as a fallback until the OBJ is available.
    // --------------------------------------------------

    // Keep separate CPU-side geometry for each model so every Chicken owns an
    // independent GPU mesh and can be positioned and animated on its own.
    std::vector<Vertex> babyVerts;
    std::vector<unsigned int> babyIdx;
    std::vector<Vertex> adultVerts;
    std::vector<unsigned int> adultIdx;
    std::vector<Vertex> regularVerts;
    std::vector<unsigned int> regularIdx;
    std::vector<Vertex> duckVerts;
    std::vector<unsigned int> duckIdx;

    // ModelLoader recognizes each filename and applies its corresponding height
    // cutoff and palette while converting the OBJ vertices.
    if (ModelLoader::LoadObj(
            "assets/BabySpecialChick.obj", babyVerts, babyIdx))
    {
        std::cout << "Successfully loaded BabySpecialChick.obj!" << std::endl;
    }
    else
    {
        std::cerr << "Failed to load BabySpecialChick.obj. Falling back to cube."
                  << std::endl;
        babyVerts = vertices;
        babyIdx = indices;
    }

    if (ModelLoader::LoadObj(
            "assets/AdultSpecialChick.obj", adultVerts, adultIdx))
    {
        std::cout << "Successfully loaded AdultSpecialChick.obj!" << std::endl;
    }
    else
    {
        std::cerr << "Failed to load AdultSpecialChick.obj. Falling back to cube."
                  << std::endl;
        adultVerts = vertices;
        adultIdx = indices;
    }

    if (ModelLoader::LoadObj(
            "assets/RegularChicken.obj", regularVerts, regularIdx))
    {
        std::cout << "Successfully loaded RegularChicken.obj!" << std::endl;
    }
    else
    {
        std::cerr << "Failed to load RegularChicken.obj. Falling back to cube."
                  << std::endl;
        regularVerts = vertices;
        regularIdx = indices;
    }

    // Load the villain duck as its own mesh; the Smart Loader recognizes "Duck"
    // in this path and applies the purple-and-neon-green palette with a 0.8f cutoff.
    if (ModelLoader::LoadObj(
            "assets/VillainDuck.obj", duckVerts, duckIdx))
    {
        std::cout << "Successfully loaded VillainDuck.obj!" << std::endl;
    }
    else
    {
        std::cerr << "Failed to load VillainDuck.obj. Falling back to cube."
                  << std::endl;
        duckVerts = vertices;
        duckIdx = indices;
    }

    // Place the baby, adult, regular chicken, and villain duck in a left-to-right
    // lineup for a clear portfolio comparison. A shared half-scale keeps their
    // display size consistent; adjust Y if a model origin differs from the ground.
    Chicken babyChick(babyVerts, babyIdx);
    babyChick.setPosition(glm::vec3(-3.0f, 0.0f, 0.0f));
    babyChick.setScale(glm::vec3(0.5f));

    Chicken adultChick(adultVerts, adultIdx);
    adultChick.setPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    adultChick.setScale(glm::vec3(0.5f));

    Chicken regularChick(regularVerts, regularIdx);
    regularChick.setPosition(glm::vec3(3.0f, 0.0f, 0.0f));
    regularChick.setScale(glm::vec3(0.5f));

    // Keep the villain duck at the far right of the lineup for easy comparison.
    Chicken villainDuck(duckVerts, duckIdx);
    villainDuck.setPosition(glm::vec3(6.0f, 0.0f, 0.0f));
    villainDuck.setScale(glm::vec3(0.5f));

    // --------------------------------------------------
    // 7. CONFIGURE THE LIGHTING
    // --------------------------------------------------

    // Position the light above and slightly in front
    // of the cube.
    glm::vec3 lightPosition(
        2.0f,
        3.0f,
        3.0f
    );

    // White light preserves the cube's original colours.
    glm::vec3 lightColor(
        1.0f,
        1.0f,
        1.0f
    );

    // General illumination across all surfaces.
    float ambientStrength = 0.35f;

    // Strong specular highlights and high shininess create a bright, concentrated
    // metallic shine on the gold vertices under the scene light.
    float specularStrength = 0.8f;
    float shininess = 128.0f;

    // --------------------------------------------------
    // 8. INITIALIZE FRAME TIMING
    //
    // Delta time ensures that movement and animation
    // behave consistently across different computers.
    // --------------------------------------------------

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    // ==================================================
    // 9. MAIN RENDER LOOP
    // Repeats until the user closes the application.
    // ==================================================

    while (!window.shouldClose())
    {
        // Calculate the time elapsed since the previous frame.
        float currentFrame =
            static_cast<float>(glfwGetTime());

        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Process keyboard input such as ESC.
        window.processInput();

        // Update camera movement using the keyboard.
        camera.processKeyboard(
            window.getNativeWindow(),
            deltaTime
        );

        // Clear the previous frame.
        window.clear();

        // --------------------------------------------------
        // 11. CAMERA VIEW MATRIX
        // Determines the camera's position and direction.
        // --------------------------------------------------

        glm::mat4 view = camera.getViewMatrix();

        // --------------------------------------------------
        // 12. PROJECTION MATRIX
        // Adapts the camera to the current window size.
        // --------------------------------------------------

        int framebufferWidth;
        int framebufferHeight;

        glfwGetFramebufferSize(
            window.getNativeWindow(),
            &framebufferWidth,
            &framebufferHeight
        );

        // Avoid dividing by zero when the window is minimized.
        if (framebufferHeight == 0 || framebufferWidth == 0)
        {
            window.pollEvents();
            continue;
        }

        float aspectRatio =
            static_cast<float>(framebufferWidth) /
            static_cast<float>(framebufferHeight);

        glm::mat4 projection =
            camera.getProjectionMatrix(aspectRatio);

        // --------------------------------------------------
        // 13. ACTIVATE THE SHADER
        // --------------------------------------------------

        shader.use();

        // Send camera transformation matrices to the GPU.
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        // Send lighting properties to the GPU.
        shader.setVec3("lightPos", lightPosition);
        shader.setVec3("lightColor", lightColor);

        // Send the camera position for specular calculations.
        shader.setVec3("viewPos", camera.getPosition());

        // Send lighting intensity settings.
        shader.setFloat("ambientStrength", ambientStrength);
        shader.setFloat("specularStrength", specularStrength);
        shader.setFloat("shininess", shininess);

        // Update and draw each chicken with the same frame delta for smooth,
        // frame-rate-independent animation across the three models.
        babyChick.update(deltaTime);
        babyChick.draw(shader);
        adultChick.update(deltaTime);
        adultChick.draw(shader);
        regularChick.update(deltaTime);
        regularChick.draw(shader);
        villainDuck.update(deltaTime);
        villainDuck.draw(shader);

        // Display the completed frame.
        window.swapBuffers();

        // Process pending keyboard and mouse events.
        window.pollEvents();
    }

    // --------------------------------------------------
    // 15. CLEANUP
    //
    // Mesh and Shader destructors automatically release
    // their OpenGL resources when they leave scope.
    // The Window destructor handles GLFW cleanup.
    // --------------------------------------------------

    return 0;
}
