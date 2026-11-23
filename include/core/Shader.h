
#ifndef SHADER_H
#define SHADER_H

#include <GL/glew.h>
#include <glm/glm.hpp>

// Compiles and owns the scene shader program and provides typed uniform setters.
class Shader
{
private:
    GLuint programID;

    GLuint compileShader(
        GLenum type,
        const char* source
    );

public:
    Shader(
        const char* vertexSource,
        const char* fragmentSource
    );

    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;

    void setMat4(
        const char* name,
        const glm::mat4& matrix
    ) const;

    void setVec3(
        const char* name,
        const glm::vec3& value
    ) const;

    void setFloat(
        const char* name,
        float value
    ) const;

    bool isValid() const;

    // Allows other rendering classes to access the shader program ID.
    GLuint getID() const;
};

#endif
