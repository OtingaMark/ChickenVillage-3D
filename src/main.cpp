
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
PHASE 3: Create and initialise the application
PHASE 4: Construct the village environment
PHASE 5: Create and position the characters
PHASE 6: Configure lighting
PHASE 7: Run the rendering and animation loop
PHASE 8: Cleanly terminate the application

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
#include <algorithm>
#include <cmath>
#include <iostream>

// Core graphics engine.
#include "core/Window.h"
#include "core/Shader.h"

// Camera and model loading.
#include "graphics/Camera.h"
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
    uniform float objectOpacity;
    // Set per bird; zero leaves ordinary vertex-colour plumage unchanged.
    uniform float featherWetness;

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

        // Fresh down is slightly compacted and desaturated, with a broader wet sheen.
        vec3 wetTint = mix(vertexColor,
                           mix(vertexColor, vec3(dot(vertexColor, vec3(0.299, 0.587, 0.114))), 0.18),
                           featherWetness);
        float wetShininess = mix(shininess, max(6.0, shininess * 0.48), featherWetness);
        float specularFactor = pow(
            max(dot(viewDirection, reflectionDirection), 0.0),
            wetShininess
        );

        vec3 specular =
            specularStrength * mix(1.0, 1.65, featherWetness) * specularFactor * lightColor;

        // Combine the lighting components.
        vec3 result =
            (ambient + diffuse) * wetTint * mix(1.0, 0.94, featherWetness) + specular;

        FragColor = vec4(
            clamp(result, 0.0, 1.0),
            objectOpacity
        );
    }
    )";


} // End anonymous namespace



// =============================================================
// PHASE 3: CREATE AND INITIALISE THE APPLICATION
// =============================================================

int main()
{
    // ---------------------------------------------------------
    // 3.1 CREATE THE WINDOW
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
    // Alpha blending supports brief character reveals and opening transitions.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    // Disable face culling because some procedural meshes
    // may have triangles with inconsistent winding directions.
    glDisable(GL_CULL_FACE);


    // ---------------------------------------------------------
    // 3.2 CREATE THE MAIN SHADER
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
    // 3.3 CREATE THE CAMERA
    // ---------------------------------------------------------

    Camera camera;

    // Attach mouse and keyboard input to the window.
    camera.attachToWindow(
        window.getNativeWindow()
    );


    // =========================================================
    // PHASE 4: CONSTRUCT THE VILLAGE ENVIRONMENT
    // =========================================================

    /*
    This section creates the objects that form the village.

    Each object is managed by its own class. This keeps
    environment code separate from the main rendering loop.
    */


    // ---------------------------------------------------------
    // 4.1 TERRAIN AND GENERAL ENVIRONMENT
    // ---------------------------------------------------------

    VillageScene villageScene;
    CinematicController cinematic;
    CinematicTitles cinematicTitles;
    bool cinematicMode = true;
    bool previousSpace = false;
    bool previousR = false;
    bool previousF = false;


    // =========================================================
    // PHASE 5: CREATE AND POSITION THE CHARACTERS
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
    // 5.1 CHARACTER OBJECTS ARE OWNED BY THE SCENE
    // ---------------------------------------------------------

    // The scene class builds and owns the four main characters,
    // keeping the setup in one reusable unit rather than leaving it
    // spread across the entire render loop.


    // =========================================================
    // PHASE 6: CONFIGURE SCENE LIGHTING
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

    // Ordinary scene meshes start dry; Chicken::draw sets this per character.
    shader.setFloat("featherWetness",0.0f);

    shader.setFloat(
        "shininess",
        32.0f
    );


    // =========================================================
    // PHASE 7: MAIN RENDERING AND ANIMATION LOOP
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
        // 7.1 CALCULATE FRAME TIME
        // -----------------------------------------------------

        float currentFrame =
            static_cast<float>(glfwGetTime());

        float deltaTime =
            currentFrame - lastFrame;

        lastFrame = currentFrame;


        // -----------------------------------------------------
        // 7.2 PROCESS USER INPUT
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
        // 7.3 CLEAR THE PREVIOUS FRAME
        // -----------------------------------------------------

        const float cinematicBrightness = cinematicMode ? cinematic.brightness() : 1.0f;
        window.clear(cinematicBrightness);


        // -----------------------------------------------------
        // 7.4 CHECK WINDOW DIMENSIONS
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
        // 7.5 ACTIVATE THE MAIN SHADER
        // -----------------------------------------------------

        shader.use();


        // -----------------------------------------------------
        // 7.6 SEND CAMERA INFORMATION TO THE SHADER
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
        // 7.7 SEND LIGHTING INFORMATION TO THE SHADER
        // -----------------------------------------------------

        // A small warm shift late in the trailer gives the hero ending a sunset feel.
        const float lightPhase=cinematicMode
            ? std::clamp(cinematic.elapsed()/CinematicController::Duration,0.0f,1.0f) : 0.0f;
        const float warmBlend=0.55f*lightPhase*lightPhase*(3.0f-2.0f*lightPhase);
        const glm::vec3 trailerLightColor=glm::mix(lightColor,glm::vec3(1.0f,0.84f,0.68f),warmBlend);
        const float orbit=cinematic.elapsed()*0.035f;
        const glm::vec3 trailerLightPosition=lightPosition+glm::vec3(2.0f*std::sin(orbit),0.0f,1.5f*std::cos(orbit));
        shader.setVec3("lightPos",trailerLightPosition);
        shader.setVec3("lightColor",trailerLightColor*cinematicBrightness);

        shader.setFloat("ambientStrength",(0.48f-0.04f*warmBlend)*cinematicBrightness);
        shader.setFloat("specularStrength",0.18f*cinematicBrightness);
        shader.setFloat("objectOpacity",1.0f);


        // -----------------------------------------------------
        // 7.8 DRAW THE VILLAGE ENVIRONMENT
        // -----------------------------------------------------

        /*
        Each environment object receives the same shader
        program and uses its own model transformation.
        */

        GLuint sceneProgram = shader.getID();

        villageScene.drawEnvironment(sceneProgram);

        // -----------------------------------------------------
        // 7.9 UPDATE CHARACTER ANIMATIONS
        // -----------------------------------------------------

        if (cinematicMode)
        {
            cinematic.update(deltaTime, villageScene, camera);
        }
        // Manual camera mode freezes the authored scene clock too. This prevents
        // gait phase and hatching pose from advancing while the story is paused.


        // -----------------------------------------------------
        // 7.10 DRAW THE CHARACTERS
        // -----------------------------------------------------

        villageScene.drawCharacters(shader);

        // Screen-space bitmap titles provide brief movie-trailer chapter cards.
        if(cinematicMode)
            cinematicTitles.draw(shader,cinematic.titleCard(),cinematic.titleOpacity());

        // -----------------------------------------------------
        // 7.11 DISPLAY THE COMPLETED FRAME
        // -----------------------------------------------------

        window.swapBuffers();

        window.pollEvents();
    }


    // =========================================================
    // PHASE 8: TERMINATE THE APPLICATION
    // =========================================================

    /*
    The Window and Shader objects manage their own resources.
    When main() ends, their destructors release those resources.
    */

    return 0;
}
