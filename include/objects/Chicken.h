#ifndef CHICKEN_H
#define CHICKEN_H

#include "graphics/Mesh.h"
#include "core/Shader.h" // So we can pass the shader to the draw function
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory> // For std::unique_ptr

class Chicken {
private:
    // We use a "smart pointer" (unique_ptr) to hold the Mesh. 
    // ELI5: It automatically deletes the 3D data from the GPU's memory 
    // when the Chicken is destroyed, preventing memory leaks!
    std::unique_ptr<Mesh> mesh;

    // Transform: Where the chicken is, how it's rotated, and how big it is
    glm::vec3 position;
    glm::vec3 rotation; // Measured in radians
    glm::vec3 scale;

public:
    // Constructor: Builds the chicken using 3D vertex data
    Chicken(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

    // Update: Called every frame. This is where we will put animation logic later!
    void update(float deltaTime);

    // Draw: Tells the GPU to draw this specific chicken
    void draw(Shader& shader) const;

    // Helper functions to move the chicken around later
    void setPosition(const glm::vec3& newPos) { position = newPos; }
    void setScale(const glm::vec3& newScale) { scale = newScale; }
    glm::vec3 getPosition() const { return position; }
    glm::vec3 getScale() const { return scale; }
};

#endif