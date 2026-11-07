
#include <iostream>
#include <cmath>
#include <utility>
#include <vector>
 #include "objects/Chicken.h"
 #include "graphics/ModelLoader.h"

// OpenGL and window management libraries
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// GLM libraries for 3D mathematics and transformations
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
    // 6. LOAD THE CHICKEN MODEL
    // Use the cube geometry as a fallback until the OBJ is available.
    // --------------------------------------------------

    std::vector<Vertex> chickVertices;
    std::vector<unsigned int> chickIndices;

      if (ModelLoader::LoadObj("C:/Users/omwen/projects/ChickenVillage-3D/assets/SpecialChick.obj", chickVertices, chickIndices))
    {
        std::cout << "Successfully loaded SpecialChick.obj!" << std::endl;
    }
    else
    {
        std::cerr << "Failed to load model. Falling back to cube." << std::endl;
        chickVertices = vertices;
        chickIndices = indices;
    }

    // Place ten chickens evenly around a horizontal circle with a radius of 3 units.
    std::vector<Chicken> flock;
    flock.reserve(10);

    for (int i = 0; i < 10; ++i)
    {
        // Divide one full turn (2π radians) into ten equal angles. Cosine gives
        // each chick's X coordinate and sine gives its Z coordinate on the circle.
        float angle = (i / 10.0f) * 2.0f * 3.14159f;
        glm::vec3 position(
            std::cos(angle) * 3.0f,
            0.0f,
            std::sin(angle) * 3.0f
        );

        Chicken tempChick(chickVertices, chickIndices);
        tempChick.setPosition(position);
        tempChick.setScale(glm::vec3(0.5f));

        // Chicken owns its Mesh through a unique_ptr, so it cannot be copied.
        // std::move transfers that ownership into the flock vector.
        flock.push_back(std::move(tempChick));
    }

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

        // Update and draw each chicken at its own position in the flock.
        for (auto& chick : flock)
        {
            chick.update(deltaTime);
            chick.draw(shader);
        }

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
