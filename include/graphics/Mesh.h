
#ifndef CHICKEN_VILLAGE_MESH_H
#define CHICKEN_VILLAGE_MESH_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <vector>

// Interleaved CPU-side vertex layout uploaded into the mesh's OpenGL buffers.
struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
};

// Move-only owner of one indexed triangle mesh and its VAO/VBO/EBO resources.
class Mesh
{
public:
    Mesh() = default;

    Mesh(
        const std::vector<Vertex>& vertices,
        const std::vector<unsigned int>& indices
    );

    ~Mesh();

    // Mesh objects own OpenGL resources, so copying is not allowed.
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    // Allow ownership of OpenGL resources to be transferred.
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;

    bool valid() const
    {
        return VAO != 0 && indexCount > 0;
    }

private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

    GLsizei indexCount = 0;

    void setupMesh();
    void release() noexcept;
};

#endif
