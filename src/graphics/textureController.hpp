#ifndef TEXTURE_CONTROLLER
#define TEXTURE_CONTROLLER

#include <glad\glad.h>

#include "..\utils\logger.hpp"

class Texture {
private:
    GLuint TEX{};

    void bind();

public:
    inline static Logger logger{ "Texture" };

    GLint texWrapS{}, texWrapT{};
    GLint minFilter{}, magFilter{};

    GLint level{}, internalFormat{};
    GLenum format{}, type{};

    GLsizei width{}, height{};

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture();

    Texture(GLint minFilter, GLint magFilter, GLint texWrapS = GL_CLAMP_TO_BORDER, GLint texWrapT = GL_CLAMP_TO_BORDER);

    Texture(const void* data, GLsizei width, GLenum type, GLsizei height, GLenum fileFormat, GLint internalFormat,
        GLint minFilter = GL_LINEAR, GLint magFilter = GL_LINEAR_MIPMAP_LINEAR, GLint texWrapS = GL_CLAMP_TO_BORDER, GLint texWrapT = GL_CLAMP_TO_BORDER);

    Texture(const char* fileName, GLenum fileFormat, GLint internalFormat,
        GLint minFilter = GL_LINEAR, GLint magFilter = GL_LINEAR_MIPMAP_LINEAR, GLint texWrapS = GL_CLAMP_TO_BORDER, GLint texWrapT = GL_CLAMP_TO_BORDER);
    
    Texture(Texture&& other) noexcept;

    Texture& operator=(Texture&& other) noexcept;

    void bind(unsigned textureUnit);
    static void unbind();

    void initParameters();

    void load(const void* data = 0);
    void load(const void* data, GLsizei width, GLsizei height);
    void genMipmap();

    void make(const void* data = 0);
    void make(const void* data, GLsizei width, GLsizei height);

    void makeFromFile(const char* fileName);
    void makeFromFile(const char* fileName, GLint fileFormat, GLint internalFormat);
    void makeFromFileAuto(const char* fileName);
    void makeFromFileAuto(const char* fileName, GLint internalFormat);

    GLuint getID();

    ~Texture();
};

#endif