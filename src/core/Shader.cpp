
#include "core/Shader.h"

#include <iostream>

Shader::Shader(
    const char* vertexSource,
    const char* fragmentSource
)
    : programID(0)
{
    // Compile both stages independently so a failed vertex/fragment stage can
    // report its own source log before any program link is attempted.
    GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    if (vertexShader == 0)
        return;

    GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (fragmentShader == 0)
    {
        glDeleteShader(vertexShader);
        return;
    }

    programID = glCreateProgram();

    glAttachShader(programID, vertexShader);
    glAttachShader(programID, fragmentShader);

    glLinkProgram(programID);

    GLint success;

    glGetProgramiv(
        programID,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        char infoLog[512];

        glGetProgramInfoLog(
            programID,
            512,
            nullptr,
            infoLog
        );

        std::cerr << "Shader linking error:\n"
                  << infoLog << '\n';

        glDeleteProgram(programID);
        programID = 0;
    }

    // A linked program keeps the compiled code; the temporary shader objects can go.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

GLuint Shader::compileShader(
    GLenum type,
    const char* source
)
{
    // OpenGL copies the shader source during compilation, then reports errors here.
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        char infoLog[512];

        glGetShaderInfoLog(
            shader,
            512,
            nullptr,
            infoLog
        );

        std::cerr << "Shader compilation error:\n"
                  << infoLog << '\n';

        glDeleteShader(shader);

        return 0;
    }

    return shader;
}

Shader::~Shader()
{
    if (programID != 0)
        glDeleteProgram(programID);
}

void Shader::use() const
{
    if (programID != 0)
        glUseProgram(programID);
}

void Shader::setMat4(
    const char* name,
    const glm::mat4& matrix
) const
{
    GLint location =
        glGetUniformLocation(programID, name);

    if (location != -1)
    {
        glUniformMatrix4fv(
            location,
            1,
            GL_FALSE,
            &matrix[0][0]
        );
    }
}

void Shader::setVec3(
    const char* name,
    const glm::vec3& value
) const
{
    GLint location =
        glGetUniformLocation(programID, name);

    if (location != -1)
    {
        glUniform3fv(
            location,
            1,
            &value[0]
        );
    }
}

void Shader::setFloat(
    const char* name,
    float value
) const
{
    GLint location =
        glGetUniformLocation(programID, name);

    if (location != -1)
    {
        glUniform1f(location, value);
    }
}

bool Shader::isValid() const
{
    return programID != 0;
}

GLuint Shader::getID() const
{
    return programID;
}
