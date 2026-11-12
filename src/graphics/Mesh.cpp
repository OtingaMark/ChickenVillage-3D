
#include "graphics/Mesh.h"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

Mesh::Mesh(
    const std::vector<Vertex>& vertices,
    const std::vector<unsigned int>& indices
)
{
    if (vertices.empty() || indices.empty())
    {
        throw std::invalid_argument(
            "Mesh requires vertices and indices."
        );
    }

    if (indices.size() > static_cast<std::size_t>(
            std::numeric_limits<GLsizei>::max()))
    {
        throw std::length_error(
            "Mesh contains too many indices."
        );
    }

    for (unsigned int index : indices)
    {
        if (index >= vertices.size())
        {
            throw std::out_of_range(
                "Mesh index references a non-existent vertex."
            );
        }
    }

    indexCount = static_cast<GLsizei>(indices.size());

    // Generate OpenGL objects.
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    if (VAO == 0 || VBO == 0 || EBO == 0)
    {
        release();

        throw std::runtime_error(
            "Failed to create OpenGL mesh buffers."
        );
    }

    glBindVertexArray(VAO);

    // Upload vertex data.
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(Vertex)
        ),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Upload index data.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            indices.size() * sizeof(unsigned int)
        ),
        indices.data(),
        GL_STATIC_DRAW
    );

    // Configure vertex attributes.
    setupMesh();

    // Unbind the VAO.
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::setupMesh()
{
    // Position: attribute location 0.
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, position)
        )
    );

    glEnableVertexAttribArray(0);

    // Colour: attribute location 1.
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, color)
        )
    );

    glEnableVertexAttribArray(1);

    // Normal: attribute location 2.
    glVertexAttribPointer(
        2,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, normal)
        )
    );

    glEnableVertexAttribArray(2);
}

Mesh::~Mesh()
{
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : VAO(std::exchange(other.VAO, 0)),
      VBO(std::exchange(other.VBO, 0)),
      EBO(std::exchange(other.EBO, 0)),
      indexCount(std::exchange(other.indexCount, 0))
{
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this != &other)
    {
        release();

        VAO = std::exchange(other.VAO, 0);
        VBO = std::exchange(other.VBO, 0);
        EBO = std::exchange(other.EBO, 0);
        indexCount = std::exchange(other.indexCount, 0);
    }

    return *this;
}

void Mesh::release() noexcept
{
    // The OpenGL context must still be current when resources are released.
    if (EBO != 0)
    {
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }

    if (VBO != 0)
    {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO != 0)
    {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    indexCount = 0;
}

void Mesh::draw() const
{
    if (!valid())
    {
        return;
    }

    glBindVertexArray(VAO);

    glDrawElements(
        GL_TRIANGLES,
        indexCount,
        GL_UNSIGNED_INT,
        nullptr
    );

    glBindVertexArray(0);
}
