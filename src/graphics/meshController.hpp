#ifndef MESH_CONTROLLER_HPP
#define MESH_CONTROLLER_HPP

#include <glad\glad.h>
#include <glm.hpp>

#include "shaderLoader.hpp"

#include "..\utils\logger.hpp"

using glm::vec3, glm::dvec3, glm::mat4, glm::dmat4;

class Mesh {
private:
    GLuint VBO{}, VAO{}, EBO{};
    GLuint _verticesCount{}, _vertexSize{}, _indicesCount{};
    GLenum _drawMode{};

    dmat4 _origin{ dmat4(1.) };
    dmat4 _transformation{ dmat4(1.) };

    void loadData(const float* verticesData, GLuint verticesCount, GLuint vertexSize);
    void loadElementBuffer(const unsigned* indicesData, GLuint indicesCount);

public:
    inline static Logger logger{ "Mesh" };

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh();
    Mesh(const float* verticesData, GLuint verticesCount, GLuint vertexSize, GLenum drawMode = GL_TRIANGLES);
    Mesh(const float* verticesData, GLuint verticesCount, GLuint vertexSize,
        const unsigned* indicesData, GLuint indicesCount, GLenum drawMode = GL_TRIANGLES);
    Mesh(Mesh&& other) noexcept;

    Mesh& operator=(Mesh&& other) noexcept;

    void setAttribPointer(GLuint location, GLuint vectorSize, GLuint offset);

    void setTransform(dmat4 transformation);
    dmat4 getTransform();

    void bakeTransformAsOrigin();
    dmat4 getOrigin();

    void transformScale(dvec3 scaling);
    void transformRotate(dvec3 axis, double angle);
    void transformTranslate(dvec3 translation);
    void transformAdd(dmat4 transformation);

    void transformReset();
    void originReset();

    void draw(const Shader* shader = nullptr);

    void destroy();
    ~Mesh();
};

#endif