#include "shaderLoader.hpp"

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>

using std::string, std::stringstream;
using std::ifstream;

Shader::Shader() : logger{ "Shader" } {
    programID = glCreateProgram();
}

Shader::Shader(Shader&& other) noexcept {
    logger.logMessage(Logger::DEBUG1, "Move constructor called", programID);

    *this = std::move(other);
}

Shader& Shader::operator=(Shader&& other) noexcept {
    logger.logMessage(Logger::DEBUG2, "Operator= called", programID);

    if (this != &other) {
        if (programID != 0) {
            glDeleteProgram(programID);
        }
        programID = other.programID;

        other.programID = 0;
    }
    return *this;
}

void Shader::attachCompile(const char* shaderFilePath, GLenum shaderType) {
    logger.logMessage(Logger::INFO, "Loading started: " + string(shaderFilePath), programID);
    if (programID == 0) {
        logger.logMessage(Logger::ERROR, "Shader program not created (programID = 0)", programID);
        return;
    }

    string shaderCode;
    ifstream shaderFile;

    shaderFile.exceptions(ifstream::failbit | ifstream::badbit);

    try {
        shaderFile.open(shaderFilePath);

        stringstream shaderStream;
        shaderStream << shaderFile.rdbuf();
        shaderFile.close();

        shaderCode = shaderStream.str();
    } catch (ifstream::failure e) {
        logger.logMessage(Logger::ERROR, "File " + string(shaderFilePath) + " not successfully readed", programID);
        return;
    }

    logger.logMessage(Logger::INFO, "Compilation started: " + string(shaderFilePath), programID);

    GLint success;
    GLchar infoLog[512];
    const GLchar* cShaderCode{ shaderCode.c_str() };

    GLuint shaderID{ glCreateShader(shaderType) };
    glShaderSource(shaderID, 1, &cShaderCode, NULL);
    glCompileShader(shaderID);

    glGetShaderiv(shaderID, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shaderID, 512, NULL, infoLog);
        logger.logMessage(Logger::ERROR, "Compilation:\n" + string(infoLog), programID);
        return;
    }

    glAttachShader(programID, shaderID);

    glDeleteShader(shaderID);

    logger.logMessage(Logger::INFO, "Successfully attached: " + string(shaderFilePath), programID);
}

void Shader::link() {
    logger.logMessage(Logger::INFO, "Program linking started", programID);
    if (programID == 0) {
        logger.logMessage(Logger::ERROR, "Shader program not created (programID = 0)", programID);
        return;
    }

    glLinkProgram(programID);

    GLint success;
    GLchar infoLog[512];

    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(programID, 512, NULL, infoLog);
        logger.logMessage(Logger::ERROR, "Linking:\n" + string(infoLog), programID);
        return;
    }
    
    logger.logMessage(Logger::INFO, "Program linking successfully ended", programID);
}

void Shader::use() const {
    if (programID != 0) {
        glUseProgram(programID);
    }
}

void Shader::setUnsigned(const GLchar* name, unsigned value) const {
    use();
    if (programID != 0) {
        glUniform1ui(glGetUniformLocation(programID, name), value);
    }
}

void Shader::setInt(const GLchar* name, int value) const {
    use();
    if (programID != 0) {
        glUniform1i(glGetUniformLocation(programID, name), value);
    }
}

void Shader::setFloat(const GLchar* name, float value) const {
    use();
    if (programID != 0) {
        glUniform1f(glGetUniformLocation(programID, name), value);
    }
}

void Shader::setVec2f(const GLchar* name, glm::vec2 value) const {
    use();
    if (programID != 0) {
        glUniform2f(glGetUniformLocation(programID, name), value.x, value.y);
    }
}
void Shader::setVec3f(const GLchar* name, glm::vec3 value) const {
    use();
    if (programID != 0) {
        glUniform3f(glGetUniformLocation(programID, name), value.x, value.y, value.z);
    }
}

void Shader::setDouble(const GLchar* name, double value) const {
    use();
    if (programID != 0) {
        glUniform1d(glGetUniformLocation(programID, name), value);
    }
}

void Shader::setMat4f(const GLchar* name, mat4 value) const {
    use();
    if (programID != 0) {
        glUniformMatrix4fv(glGetUniformLocation(programID, name), 1, GL_FALSE, glm::value_ptr(value));
    }
}

Shader::~Shader() {
    if (programID != 0) {
        glDeleteProgram(programID);
    }
}