#ifndef CHICKEN_VILLAGE_MESH_H
#define CHICKEN_VILLAGE_MESH_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#ifndef MESH_H
#define MESH_H

#include <GL/glew.h>
#include <vector>

struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
    float position[3];
    float color[3];
    float normal[3];
};

class Mesh
{
public:
    Mesh() = default;
    Mesh(const std::vector<Vertex>& vertices,
         const std::vector<unsigned int>& indices);
private:
    GLuint VAO;
    GLuint VBO;
    GLuint EBO;

    unsigned int indexCount;

    void setupMesh();

public:
    Mesh(
        const std::vector<Vertex>& vertices,
        const std::vector<unsigned int>& indices
    );

    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;
    bool valid() const { return VAO != 0 && indexCount > 0; }

private:
    void release() noexcept;

    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    GLsizei indexCount = 0;
};

#endif
    void draw() const;
};

#endif
