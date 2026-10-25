#include "meshController.hpp"

#include <gtc/matrix_transform.hpp>

#include <iostream>

Mesh::Mesh() : VBO{}, VAO{}, EBO{}, _verticesCount{}, _vertexSize{}, _indicesCount{}, _drawMode{ GL_TRIANGLES } {
}

Mesh::Mesh(const float* verticesData, GLuint verticesCount, GLuint vertexSize, GLenum drawMode) :
VBO{}, VAO{}, EBO{}, _verticesCount{ verticesCount }, _vertexSize{ vertexSize }, _indicesCount{}, _drawMode{ drawMode } {
    logger.logMessage(Logger::DEBUG0, "Loading vertices data...", VAO);

    loadData(verticesData, verticesCount, vertexSize);
}

Mesh::Mesh(const float* verticesData, GLuint verticesCount, GLuint vertexSize, const unsigned* indicesData, GLuint indicesCount, GLenum drawMode) :
VBO{}, VAO{}, EBO{}, _verticesCount{ verticesCount }, _vertexSize{ vertexSize }, _indicesCount{ indicesCount }, _drawMode{ drawMode } {
    logger.logMessage(Logger::DEBUG0, "Loading vertices and indices data...", VAO);

    loadData(verticesData, verticesCount, vertexSize);
    loadElementBuffer(indicesData, indicesCount);
}

Mesh::Mesh(Mesh&& other) noexcept {
    logger.logMessage(Logger::DEBUG1, "Move constructor called", VAO);

    *this = std::move(other);
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    logger.logMessage(Logger::DEBUG2, "Operator= called", VAO);

    if (this != &other) {
        destroy();

        VBO = other.VBO;
        VAO = other.VAO;
        EBO = other.EBO;

        _verticesCount = other._verticesCount;
        _vertexSize = other._vertexSize;
        _indicesCount = other._indicesCount;
        _drawMode = other._drawMode;

        _origin = other._origin;
        _transformation = other._transformation;

        other.VBO = 0;
        other.VAO = 0;
        other.EBO = 0;
    }
    return *this;
}

void Mesh::loadData(const float* verticesData, GLuint verticesCount, GLuint vertexSize) {
    if (VBO || VAO) {
        logger.logMessage(Logger::ERROR, "Attempt to owerwrite inited VBO or VAO", VAO);
        return;
    }

    glGenBuffers(1, &VBO);
    glGenVertexArrays(1, &VAO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    if (!verticesCount || !vertexSize || !verticesData) {
        logger.logMessage(Logger::ERROR, "Wrong vertices data: verticesCount=" +
            std::to_string(verticesCount) + ", vertexSize" + std::to_string(vertexSize), VAO);
        exit(-1);
    }
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * verticesCount * vertexSize, verticesData, GL_STATIC_DRAW);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::setAttribPointer(GLuint location, GLuint vectorSize, GLuint offset) {
    if (!VBO || !VAO) {
        logger.logMessage(Logger::ERROR, "Attempt to bind uninited VBO or VAO while setting attrib pointer", VAO);
        return;
    }

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glVertexAttribPointer(location, vectorSize, GL_FLOAT, GL_FALSE, sizeof(float) * _vertexSize, (void*)(sizeof(float) * offset));
    glEnableVertexAttribArray(location);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::loadElementBuffer(const unsigned* indicesData, GLuint indicesCount) {
    if (!VBO || !VAO) {
        logger.logMessage(Logger::ERROR, "Attempt to bind uninited VBO or VAO while loading indices data", VAO);
        return;
    }

    if (EBO) {
        logger.logMessage(Logger::ERROR, "Attempt to owerwrite inited EBO", VAO);
        return;
    }

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    if (!indicesCount || !indicesData) {
        logger.logMessage(Logger::ERROR, "Wrong vertices data: indicesCount=" + std::to_string(indicesCount), VAO);
        exit(-1);
    }

    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned) * indicesCount, indicesData, GL_STATIC_DRAW);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void Mesh::setTransform(dmat4 transformation) {
    _transformation = transformation;
}
dmat4 Mesh::getTransform() {
    return _transformation;
}

void Mesh::bakeTransformAsOrigin() {
    _origin = _transformation;
}
dmat4 Mesh::getOrigin() {
    return _origin;
}

void Mesh::transformScale(dvec3 scaling){
    _transformation = glm::scale(dmat4(1.), scaling) * _transformation;
}
void Mesh::transformRotate(dvec3 axis, double angle){
    _transformation = glm::rotate(dmat4(1.), angle, axis) * _transformation;
}
void Mesh::transformTranslate(dvec3 translation){
    _transformation = glm::translate(dmat4(1.), translation) * _transformation;
}
void Mesh::transformAdd(dmat4 transformation) {
    _transformation = transformation * _transformation;
}

void Mesh::transformReset() {
    _transformation = _origin;
}
void Mesh::originReset() {
    _origin = dmat4(1.);
}

void Mesh::draw(const Shader* shader) {
    if (!VBO || !VAO) {
        logger.logMessage(Logger::WARNING, "Attempt to draw uninited VBO or VAO", VAO);
        return;
    }

    if (shader) {
        shader->use();
        shader->setMat4f("model", mat4(_transformation));
    }

    glBindVertexArray(VAO);
    if (EBO) {
        glDrawElements(_drawMode, _indicesCount, GL_UNSIGNED_INT, 0);
    } else {
        glDrawArrays(_drawMode, 0, _verticesCount);
    }
    glBindVertexArray(0);
}

void Mesh::destroy() {
    if (VBO || VAO || EBO) {
        logger.logMessage(Logger::DEBUG0, "Destroy called", VAO);
    } else {
        logger.logMessage(Logger::DEBUG1, "Destroy called (empty)", VAO);
    }

    originReset();
    transformReset();

    if (VBO) {
        logger.logMessage(Logger::DEBUG1, "VBO deleting", VAO);
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO) {
        logger.logMessage(Logger::DEBUG1, "VAO deleting", VAO);
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    if (EBO) {
        logger.logMessage(Logger::DEBUG1, "EBO deleting", VAO);
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }
}

Mesh::~Mesh() {
    destroy();
}