#include "objects/Chicken.h"

#include <cmath>

// Constructor: Set up the chicken with a mesh and default starting values
Chicken::Chicken(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : position(0.0f, 0.0f, 0.0f),     // Starts at the center of the world (X=0, Y=0, Z=0)
      rotation(0.0f, 0.0f, 0.0f),     // No rotation initially
      scale(1.0f, 1.0f, 1.0f)         // Normal size (100%)
{
    // Create the mesh. std::make_unique safely builds it in memory.
    mesh = std::make_unique<Mesh>(vertices, indices);
}

void Chicken::update(float deltaTime) {
    // Accumulate elapsed seconds so the bob follows a continuous time-based cycle,
    // independent of how many frames the application renders per second.
    static float totalTime = 0.0f;
    totalTime += deltaTime;

    // sin() oscillates between -1 and +1. Multiplying by 0.1 scales that range
    // to a vertical displacement of -0.1 to +0.1 world units. The factor 2.0
    // controls the angular frequency (radians per second), setting the bob speed.
    position.y = std::sin(totalTime * 2.0f) * 0.1f;

    // Add rotation in radians per elapsed second, keeping the turn speed
    // consistent across frame rates (0.5 radians per second around the Y-axis).
    rotation.y += deltaTime * 0.5f;
}

void Chicken::draw(Shader& shader) const {
    // 1. Start with a blank 4x4 "Identity" matrix (like a blank canvas)
    glm::mat4 model = glm::mat4(1.0f);

    // 2. Apply Transformations. 
    // ELI5: Order matters in 3D math! We usually Scale -> Rotate -> Translate (Move).
    model = glm::translate(model, position);
    model = glm::rotate(model, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f)); // Pitch
    model = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f)); // Yaw (spinning)
    model = glm::rotate(model, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f)); // Roll
    model = glm::scale(model, scale);

    // 3. Send this final "model" matrix to the GPU so the shader knows where to draw it
    shader.setMat4("model", model);

    // 4. Command the Mesh to actually draw its triangles on the screen
    mesh->draw();
}
