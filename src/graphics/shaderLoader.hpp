#ifndef SHADER_LOADER_HPP
#define SHADER_LOADER_HPP

#include <glad\glad.h>
#include <glm.hpp>
#include <gtc\type_ptr.hpp>

#include "..\utils\logger.hpp"

using glm::mat4;

class Shader {
private:
    GLuint programID{};
    Logger logger{ "Shader" };

public:
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader();
    Shader(Shader&& other) noexcept;

    Shader& operator=(Shader&& other) noexcept;

    void attachCompile(const char* filePath, GLenum type);
    void link();
    void use() const;

    void setUnsigned(const GLchar* name, unsigned value) const;

    void setInt(const GLchar* name, int value) const;

    void setFloat(const GLchar* name, float value) const;
    void setVec2f(const GLchar* name, glm::vec2 value) const;
	void setVec3f(const GLchar* name, glm::vec3 value) const;

    void setDouble(const GLchar* name, double value) const;

    void setMat4f(const GLchar* name, mat4 value) const;

    ~Shader();
};

#endif