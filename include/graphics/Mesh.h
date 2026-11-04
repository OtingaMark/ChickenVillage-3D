#ifndef MESH_H
#define MESH_H

#include <GL/glew.h>
#include <vector>

struct Vertex
{
    float position[3];
    float color[3];
    float normal[3];
};

class Mesh
{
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

    void draw() const;
};

#endif