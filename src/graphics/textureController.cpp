#include "textureController.hpp"

#include <string>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

Texture::Texture() :
    texWrapS{ GL_CLAMP_TO_BORDER }, texWrapT{ GL_CLAMP_TO_BORDER }, minFilter{ GL_LINEAR_MIPMAP_LINEAR }, magFilter{ GL_LINEAR },
    level{}, internalFormat{}, format{}, type{ GL_UNSIGNED_BYTE }, width{}, height{} {
    
    glGenTextures(1, &TEX);

    initParameters();
}
Texture::Texture(GLint minFilter, GLint magFilter, GLint texWrapS, GLint texWrapT) :
    level{}, internalFormat{}, format{}, type{ GL_UNSIGNED_BYTE }, width{}, height{} {
    
    glGenTextures(1, &TEX);

    this->minFilter = minFilter;
    this->magFilter = magFilter;

    this->texWrapS = texWrapS;
    this->texWrapT = texWrapT;

    initParameters();
}
Texture::Texture(const void* data, GLsizei width, GLenum type, GLsizei height, GLenum fileFormat, GLint internalFormat,
    GLint minFilter, GLint magFilter, GLint texWrapS, GLint texWrapT) : level{} {

    glGenTextures(1, &TEX);

    this->minFilter = minFilter;
    this->magFilter = magFilter;

    this->texWrapS = texWrapS;
    this->texWrapT = texWrapT;

    initParameters();

    this->width = width;
    this->height = height;

    this->internalFormat = internalFormat;
    this->format = fileFormat;

    this->type = type;

    make(data);
}
Texture::Texture(const char* fileName, GLenum fileFormat, GLint internalFormat,
    GLint minFilter, GLint magFilter, GLint texWrapS, GLint texWrapT) : level{}, type{ GL_UNSIGNED_BYTE } {

    glGenTextures(1, &TEX);

    this->minFilter = minFilter;
    this->magFilter = magFilter;

    this->texWrapS = texWrapS;
    this->texWrapT = texWrapT;

    initParameters();

    this->internalFormat = internalFormat;
    this->format = fileFormat;

    makeFromFile(fileName);
}

Texture::Texture(Texture&& other) noexcept {
    logger.logMessage(Logger::DEBUG1, "Move constructor called", TEX);

    *this = std::move(other);
}

Texture& Texture::operator=(Texture&& other) noexcept {
    logger.logMessage(Logger::DEBUG2, "Operator= called", TEX);

    if (this != &other) {
        if (TEX != 0) {
            glDeleteTextures(1, &TEX);
        }

        TEX = other.TEX;

        texWrapS = other.texWrapS;
        texWrapT = other.texWrapT;

        minFilter = other.minFilter;
        magFilter = other.magFilter;

        format = other.format;
        internalFormat = other.internalFormat;

        type = other.type;
        level = other.level;

        width = other.width;
        height = other.height;

        other.TEX = 0;
    }
    return *this;
}

void Texture::bind() {
    glBindTexture(GL_TEXTURE_2D, TEX);
}
void Texture::bind(unsigned textureUnit) {
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    bind();
}
void Texture::unbind() {
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::initParameters() {
    bind();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, texWrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, texWrapT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
    unbind();
}

void Texture::load(const void* data) {
    bind();
    glTexImage2D(GL_TEXTURE_2D, level, internalFormat, width, height, 0, format, type, data);
    unbind();
}
void Texture::load(const void* data, GLsizei width, GLsizei height) {
    this->width = width;
    this->height = height;
    load(data);
}
void Texture::genMipmap() {
    bind();
    glGenerateMipmap(GL_TEXTURE_2D);
    unbind();
}

void Texture::make(const void* data) {
    bind();
    glTexImage2D(GL_TEXTURE_2D, level, internalFormat, width, height, 0, format, type, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    unbind();
}

void Texture::make(const void* data, GLsizei width, GLsizei height) {
    this->width = width;
    this->height = height;
    make(data);
}

void Texture::makeFromFile(const char* fileName) {
    int nrChannels;
    stbi_set_flip_vertically_on_load(true);

    logger.logMessage(Logger::INFO, "Loading texture from file: " + std::string(fileName), TEX);
    unsigned char *data = stbi_load(fileName, &width, &height, &nrChannels, 0);

    make(data);
    stbi_image_free(data);
}
void Texture::makeFromFile(const char* fileName, GLint fileFormat, GLint internalFormat) {
    this->format = fileFormat;
    this->internalFormat = internalFormat;
    makeFromFile(fileName);
}

void Texture::makeFromFileAuto(const char* fileName) {
    int nrChannels;
    stbi_set_flip_vertically_on_load(true);

    logger.logMessage(Logger::INFO, "Loading texture from file: " + std::string(fileName), TEX);
    unsigned char *data = stbi_load(fileName, &width, &height, &nrChannels, 0);

    switch (nrChannels) {
        case 1: format = GL_RED; break;
        case 2: format = GL_RG; break;
        case 3: format = GL_RGB; break;
        case 4: format = GL_RGBA; break;
    }

    make(data);
    stbi_image_free(data);
}
void Texture::makeFromFileAuto(const char* fileName, GLint internalFormat) {
    this->internalFormat = internalFormat;
    makeFromFileAuto(fileName);
}

GLuint Texture::getID() {
    return TEX;
}

Texture::~Texture() {
    logger.logMessage(Logger::DEBUG0, "Destructor called", TEX);
    if (TEX != 0) {
        glDeleteTextures(1, &TEX);
        logger.logMessage(Logger::DEBUG1, "Deleted", TEX);
    }
}