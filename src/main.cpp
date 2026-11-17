
/*
===============================================================
PROJECT: CHICKEN VILLAGE
FILE: main.cpp

PURPOSE:
This is the main application file. It connects the graphics
engine, village environment, characters, lighting and animation.

PROGRAM STRUCTURE:
PHASE 1: Import libraries and project components
PHASE 2: Define the vertex and fragment shaders
PHASE 3: Create procedural chicken geometry
PHASE 4: Create and initialise the application
PHASE 5: Construct the village environment
PHASE 6: Create and position the characters
PHASE 7: Configure lighting
PHASE 8: Run the rendering and animation loop
PHASE 9: Cleanly terminate the application

===============================================================
*/


// =============================================================
// PHASE 1: IMPORT LIBRARIES AND PROJECT COMPONENTS
// =============================================================

// OpenGL and window management.
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// Mathematics for 3D graphics.
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Standard C++ libraries.
#include <iostream>
#include <vector>
#include <string>
#include <cmath>

// Core graphics engine.
#include "core/Window.h"
#include "core/Shader.h"

// Camera and model loading.
#include "graphics/Camera.h"
#include "graphics/ModelLoader.h"
#include "graphics/CharacterFactory.h"
#include "graphics/CinematicTitles.h"

// Scene composition.
#include "scenes/VillageScene.h"
#include "scenes/CinematicController.h"


// =============================================================
// PHASE 2: DEFINE THE GRAPHICS SHADERS
// =============================================================

/*
A vertex shader processes the position of every vertex.

It transforms each vertex from its local object position
into its final position on the screen.

It also calculates the surface normals used for lighting.
*/

namespace
{
    const char* sceneVertexShader = R"(
    #version 330 core

    // Input vertex attributes.
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aColor;
    layout (location = 2) in vec3 aNormal;

    // Information passed to the fragment shader.
    out vec3 FragPos;
    out vec3 Normal;
    out vec3 vertexColor;

    // Transformation matrices.
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main()
    {
        vec4 worldPosition = model * vec4(aPos, 1.0);

        FragPos = worldPosition.xyz;

        Normal = mat3(transpose(inverse(model))) * aNormal;

        vertexColor = aColor;

        gl_Position = projection * view * worldPosition;
    }
    )";


    /*
    The fragment shader determines the final colour
    of each pixel displayed on the screen.

    It combines ambient, diffuse and specular lighting.
    */

    const char* sceneFragmentShader = R"(
    #version 330 core

    in vec3 FragPos;
    in vec3 Normal;
    in vec3 vertexColor;

    out vec4 FragColor;

    uniform vec3 lightPos;
    uniform vec3 lightColor;
    uniform vec3 viewPos;

    uniform float ambientStrength;
    uniform float specularStrength;
    uniform float shininess;

    void main()
    {
        vec3 norm = normalize(Normal);

        vec3 lightDirection =
            normalize(lightPos - FragPos);

        vec3 viewDirection =
            normalize(viewPos - FragPos);

        // Ambient lighting provides basic illumination.
        vec3 ambient =
            ambientStrength * lightColor;

        // Diffuse lighting depends on the surface direction.
        float diffuseFactor = max(
            dot(norm, lightDirection),
            0.0
        );

        vec3 diffuse =
            diffuseFactor * lightColor;

        // Specular lighting creates surface highlights.
        vec3 reflectionDirection = reflect(
            -lightDirection,
            norm
        );

        float specularFactor = pow(
            max(dot(viewDirection, reflectionDirection), 0.0),
            shininess
        );

        vec3 specular =
            specularStrength * specularFactor * lightColor;

        // Combine the lighting components.
        vec3 result =
            (ambient + diffuse) * vertexColor + specular;

        FragColor = vec4(
            clamp(result, 0.0, 1.0),
            1.0
        );
    }
    )";


    // =========================================================
    // PHASE 3: PROCEDURAL CHARACTER GEOMETRY
    // =========================================================

    /*
    These functions generate temporary low-poly chicken models.

    This allows us to display characters even when the external
    OBJ models from the modelling team are unavailable.

    The generated model consists of:
    - Body
    - Head
    - Wings
    - Tail
    - Comb
    - Beak
    - Eyes
    - Legs
    - Feet
    */


    // ---------------------------------------------------------
    // 3.1 CREATE AN ELLIPSOID
    // ---------------------------------------------------------

    /*
    An ellipsoid is a stretched sphere.

    By changing its dimensions, we can create different
    character body parts using the same geometry function.
    */

    void addEllipsoid(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 centre,
        glm::vec3 dimensions,
        glm::vec3 colour,
        int rings = 8,
        int sectors = 12
    )
    {
        unsigned int start =
            static_cast<unsigned int>(vertices.size());

        // Generate vertices around the ellipsoid.
        for (int i = 0; i <= rings; ++i)
        {
            float phi =
                glm::pi<float>() * static_cast<float>(i) / rings;

            for (int j = 0; j <= sectors; ++j)
            {
                float theta =
                    2.0f * glm::pi<float>() *
                    static_cast<float>(j) / sectors;

                glm::vec3 normal(
                    std::sin(phi) * std::cos(theta),
                    std::cos(phi),
                    std::sin(phi) * std::sin(theta)
                );

                glm::vec3 position =
                    centre + normal * dimensions;

                // Store position, colour and surface normal.
                vertices.push_back({
                    position,
                    colour,
                    glm::normalize(
                        glm::vec3(
                            normal.x / dimensions.x,
                            normal.y / dimensions.y,
                            normal.z / dimensions.z
                        )
                    )
                });
            }
        }

        // Connect the vertices to form triangles.
        for (int i = 0; i < rings; ++i)
        {
            for (int j = 0; j < sectors; ++j)
            {
                unsigned int a =
                    start + i * (sectors + 1) + j;

                unsigned int b = a + sectors + 1;

                indices.insert(indices.end(), {
                    a, b, a + 1,
                    a + 1, b, b + 1
                });
            }
        }
    }


    // ---------------------------------------------------------
    // 3.2 CREATE A CUBOID
    // ---------------------------------------------------------

    /*
    Cuboids are used for parts that need a more angular shape,
    such as the legs and feet.
    */

    void addCuboid(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 centre,
        glm::vec3 dimensions,
        glm::vec3 colour
    )
    {
        glm::vec3 p[8];

        // Generate the eight corners of the cuboid.
        for (int i = 0; i < 8; ++i)
        {
            p[i] = centre + glm::vec3(
                (i & 1) ? dimensions.x : -dimensions.x,
                (i & 2) ? dimensions.y : -dimensions.y,
                (i & 4) ? dimensions.z : -dimensions.z
            );
        }

        // Define the six faces.
        const unsigned int faces[6][4] = {
            {0, 2, 3, 1},
            {4, 5, 7, 6},
            {0, 1, 5, 4},
            {2, 6, 7, 3},
            {0, 4, 6, 2},
            {1, 3, 7, 5}
        };

        const glm::vec3 normals[6] = {
            {0, 0, -1},
            {0, 0, 1},
            {0, -1, 0},
            {0, 1, 0},
            {-1, 0, 0},
            {1, 0, 0}
        };

        // Convert each face into two triangles.
        for (int face = 0; face < 6; ++face)
        {
            unsigned int base =
                static_cast<unsigned int>(vertices.size());

            for (int corner = 0; corner < 4; ++corner)
            {
                vertices.push_back({
                    p[faces[face][corner]],
                    colour,
                    normals[face]
                });
            }

            indices.insert(indices.end(), {
                base, base + 1, base + 2,
                base, base + 2, base + 3
            });
        }
    }


    // ---------------------------------------------------------
    // 3.3 BUILD A COMPLETE CHICKEN
    // ---------------------------------------------------------

    /*
    The chicken faces forward along the positive X direction.

    Its appearance is controlled by bodyColour, allowing us
    to generate blue, yellow and brown characters.
    */

    void createChicken(
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 bodyColour
    )
    {
        vertices.clear();
        indices.clear();

        glm::vec3 featherColour =
            bodyColour * 0.78f;

        glm::vec3 wingColour =
            bodyColour * 0.88f;

        glm::vec3 beakColour(1.0f, 0.48f, 0.04f);
        glm::vec3 legColour(0.85f, 0.35f, 0.04f);
        glm::vec3 eyeColour(0.025f, 0.018f, 0.012f);

        // Main body.
        addEllipsoid(
            vertices, indices,
            glm::vec3(0.0f, 0.48f, 0.0f),
            glm::vec3(0.53f, 0.43f, 0.38f),
            bodyColour
        );

        // Head.
        addEllipsoid(
            vertices, indices,
            glm::vec3(0.35f, 0.91f, 0.0f),
            glm::vec3(0.31f, 0.32f, 0.29f),
            bodyColour
        );

        // Left and right wings.
        addEllipsoid(
            vertices, indices,
            glm::vec3(-0.02f, 0.55f, 0.34f),
            glm::vec3(0.34f, 0.20f, 0.10f),
            wingColour
        );

        addEllipsoid(
            vertices, indices,
            glm::vec3(-0.02f, 0.55f, -0.34f),
            glm::vec3(0.34f, 0.20f, 0.10f),
            wingColour
        );

        // Tail feathers.
        addEllipsoid(
            vertices, indices,
            glm::vec3(-0.48f, 0.75f, 0.0f),
            glm::vec3(0.12f, 0.23f, 0.12f),
            featherColour
        );

        // Red comb.
        addEllipsoid(
            vertices, indices,
            glm::vec3(0.32f, 1.23f, 0.0f),
            glm::vec3(0.13f, 0.12f, 0.13f),
            glm::vec3(0.82f, 0.08f, 0.08f)
        );

        // Beak.
        addEllipsoid(
            vertices, indices,
            glm::vec3(0.67f, 0.86f, 0.0f),
            glm::vec3(0.19f, 0.09f, 0.11f),
            beakColour
        );

        // Eyes.
        addEllipsoid(
            vertices, indices,
            glm::vec3(0.48f, 1.00f, 0.255f),
            glm::vec3(0.055f, 0.065f, 0.035f),
            eyeColour, 6, 8
        );

        addEllipsoid(
            vertices, indices,
            glm::vec3(0.48f, 1.00f, -0.255f),
            glm::vec3(0.055f, 0.065f, 0.035f),
            eyeColour, 6, 8
        );

        // Legs.
        addCuboid(
            vertices, indices,
            glm::vec3(0.02f, 0.08f, 0.17f),
            glm::vec3(0.045f, 0.17f, 0.045f),
            legColour
        );

        addCuboid(
            vertices, indices,
            glm::vec3(0.02f, 0.08f, -0.17f),
            glm::vec3(0.045f, 0.17f, 0.045f),
            legColour
        );

        // Feet.
        addCuboid(
            vertices, indices,
            glm::vec3(0.13f, -0.08f, 0.17f),
            glm::vec3(0.16f, 0.045f, 0.09f),
            legColour
        );

        addCuboid(
            vertices, indices,
            glm::vec3(0.13f, -0.08f, -0.17f),
            glm::vec3(0.16f, 0.045f, 0.09f),
            legColour
        );
    }


    // ---------------------------------------------------------
    // 3.4 LOAD A CHARACTER OR GENERATE A FALLBACK
    // ---------------------------------------------------------

    /*
    First, the program attempts to load an OBJ model.

    If the file is unavailable, it generates a procedural
    chicken using the colour supplied by the caller.
    */

    bool loadCharacter(
        const std::string& path,
        std::vector<Vertex>& vertices,
        std::vector<unsigned int>& indices,
        glm::vec3 fallbackColour
    )
    {
        if (ModelLoader::LoadObj(path, vertices, indices))
        {
            std::cout << "Loaded model: "
                      << path << '\n';

            return true;
        }

        std::cout << "Using generated character for: "
                  << path << '\n';

        createChicken(
            vertices,
            indices,
            fallbackColour
        );

        return false;
    }

} // End of helper functions


// =============================================================
// PHASE 4: CREATE AND INITIALISE THE APPLICATION
// =============================================================

int main()
{
    // ---------------------------------------------------------
    // 4.1 CREATE THE WINDOW
    // ---------------------------------------------------------

    Window window(
        1280,
        800,
        "Chicken Village - Environment Preview"
    );

    if (!window.initialize())
    {
        std::cerr << "Failed to initialise window.\n";
        return -1;
    }

    // Enable depth testing so objects are drawn in correct order.
    glEnable(GL_DEPTH_TEST);

    // Disable face culling because some procedural meshes
    // may have triangles with inconsistent winding directions.
    glDisable(GL_CULL_FACE);


    // ---------------------------------------------------------
    // 4.2 CREATE THE MAIN SHADER
    // ---------------------------------------------------------

    Shader shader(
        sceneVertexShader,
        sceneFragmentShader
    );

    if (!shader.isValid())
    {
        std::cerr << "Failed to create scene shader.\n";
        return -1;
    }


    // ---------------------------------------------------------
    // 4.3 CREATE THE CAMERA
    // ---------------------------------------------------------

    Camera camera;

    // Attach mouse and keyboard input to the window.
    camera.attachToWindow(
        window.getNativeWindow()
    );


    // =========================================================
    // PHASE 5: CONSTRUCT THE VILLAGE ENVIRONMENT
    // =========================================================

    /*
    This section creates the objects that form the village.

    Each object is managed by its own class. This keeps
    environment code separate from the main rendering loop.
    */


    // ---------------------------------------------------------
    // 5.1 TERRAIN AND GENERAL ENVIRONMENT
    // ---------------------------------------------------------

    VillageScene villageScene;
    CinematicController cinematic;
    CinematicTitles cinematicTitles;
    bool cinematicMode = true;
    bool previousSpace = false;
    bool previousR = false;
    bool previousF = false;


    // =========================================================
    // PHASE 6: CREATE AND POSITION THE CHARACTERS
    // =========================================================

    /*
    We create four characters:

    1. Baby special blue chick
    2. Adult special blue chicken
    3. Regular yellow chicken
    4. Brown villain duck

    Each character has its own mesh, position, scale and
    animation state.
    */


    // ---------------------------------------------------------
    // 6.1 CHARACTER OBJECTS ARE OWNED BY THE SCENE
    // ---------------------------------------------------------

    // The scene class builds and owns the four main characters,
    // keeping the setup in one reusable unit rather than leaving it
    // spread across the entire render loop.


    // =========================================================
    // PHASE 7: CONFIGURE SCENE LIGHTING
    // =========================================================

    /*
    We use a directional-style light approximation.

    lightPosition determines where the light source is located.
    lightColor controls the colour of the light.

    The lighting strengths control the final appearance
    of the village and characters.
    */

    const glm::vec3 lightPosition(
        -15.0f, 25.0f, 12.0f
    );

    const glm::vec3 lightColor(
        1.0f, 0.98f, 0.92f
    );

    shader.use();

    shader.setFloat(
        "ambientStrength",
        0.48f
    );

    shader.setFloat(
        "specularStrength",
        0.18f
    );

    shader.setFloat(
        "shininess",
        32.0f
    );


    // =========================================================
    // PHASE 8: MAIN RENDERING AND ANIMATION LOOP
    // =========================================================

    /*
    This is the main loop of the application.

    It continuously:
    1. Calculates elapsed time.
    2. Processes user input.
    3. Updates the camera.
    4. Clears the previous frame.
    5. Sends camera and lighting information to the shader.
    6. Draws the village.
    7. Updates and draws the characters.
    8. Displays the completed frame.
    */


    // Used to calculate the time between frames.
    float lastFrame =
        static_cast<float>(glfwGetTime());


    while (!window.shouldClose())
    {
        // -----------------------------------------------------
        // 8.1 CALCULATE FRAME TIME
        // -----------------------------------------------------

        float currentFrame =
            static_cast<float>(glfwGetTime());

        float deltaTime =
            currentFrame - lastFrame;

        lastFrame = currentFrame;


        // -----------------------------------------------------
        // 8.2 PROCESS USER INPUT
        // -----------------------------------------------------

        window.processInput();

        GLFWwindow* nativeWindow = window.getNativeWindow();
        const bool spaceDown = glfwGetKey(nativeWindow, GLFW_KEY_SPACE) == GLFW_PRESS;
        const bool rDown = glfwGetKey(nativeWindow, GLFW_KEY_R) == GLFW_PRESS;
        const bool fDown = glfwGetKey(nativeWindow, GLFW_KEY_F) == GLFW_PRESS;
        if (spaceDown && !previousSpace && cinematicMode) cinematic.togglePause();
        if (rDown && !previousR) cinematic.restart();
        if (fDown && !previousF) cinematicMode = !cinematicMode;
        previousSpace=spaceDown; previousR=rDown; previousF=fDown;
        if (!cinematicMode) camera.processKeyboard(nativeWindow, deltaTime);


        // -----------------------------------------------------
        // 8.3 CLEAR THE PREVIOUS FRAME
        // -----------------------------------------------------

        const float cinematicBrightness = cinematicMode ? cinematic.brightness() : 1.0f;
        window.clear(cinematicBrightness);


        // -----------------------------------------------------
        // 8.4 CHECK WINDOW DIMENSIONS
        // -----------------------------------------------------

        int width = 0;
        int height = 0;

        glfwGetFramebufferSize(
            window.getNativeWindow(),
            &width,
            &height
        );

        // Avoid rendering when the window is minimised.
        if (width == 0 || height == 0)
        {
            window.pollEvents();
            continue;
        }

        float aspectRatio =
            static_cast<float>(width) /
            static_cast<float>(height);


        // -----------------------------------------------------
        // 8.5 ACTIVATE THE MAIN SHADER
        // -----------------------------------------------------

        shader.use();


        // -----------------------------------------------------
        // 8.6 SEND CAMERA INFORMATION TO THE SHADER
        // -----------------------------------------------------

        shader.setMat4(
            "view",
            camera.getViewMatrix()
        );

        shader.setMat4(
            "projection",
            camera.getProjectionMatrix(aspectRatio)
        );

        shader.setVec3(
            "viewPos",
            camera.getPosition()
        );


        // -----------------------------------------------------
        // 8.7 SEND LIGHTING INFORMATION TO THE SHADER
        // -----------------------------------------------------

        shader.setVec3(
            "lightPos",
            lightPosition
        );

        shader.setVec3(
            "lightColor",
            lightColor * cinematicBrightness
        );

        shader.setFloat("ambientStrength",0.48f*cinematicBrightness);
        shader.setFloat("specularStrength",0.18f*cinematicBrightness);


        // -----------------------------------------------------
        // 8.8 DRAW THE VILLAGE ENVIRONMENT
        // -----------------------------------------------------

        /*
        Each environment object receives the same shader
        program and uses its own model transformation.
        */

        GLuint sceneProgram = shader.getID();

        villageScene.drawEnvironment(sceneProgram);

        // -----------------------------------------------------
        // 8.9 UPDATE CHARACTER ANIMATIONS
        // -----------------------------------------------------

        if (cinematicMode) cinematic.update(deltaTime, villageScene, camera);
        else villageScene.update(deltaTime);


        // -----------------------------------------------------
        // 8.10 DRAW THE CHARACTERS
        // -----------------------------------------------------

        villageScene.drawCharacters(shader);

        // Screen-space bitmap titles provide brief movie-trailer chapter cards.
        if(cinematicMode)
            cinematicTitles.draw(shader,cinematic.titleCard(),cinematic.titleOpacity());


        // -----------------------------------------------------
        // 8.11 DISPLAY THE COMPLETED FRAME
        // -----------------------------------------------------

        window.swapBuffers();

        window.pollEvents();
    }


    // =========================================================
    // PHASE 9: TERMINATE THE APPLICATION
    // =========================================================

    /*
    The Window and Shader objects manage their own resources.
    When main() ends, their destructors release those resources.
    */

    return 0;
}
