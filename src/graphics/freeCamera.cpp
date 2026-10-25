#include "freeCamera.hpp"

FreeCamera::FreeCamera(float fov, float zNear, float zFar) {
    _fov = fov;
    _zNear = zNear;
    _zFar = zFar;
}

FreeCamera::FreeCamera(float fov, float zNear, float zFar, float zNearFarther, float zFarFarther) {
    _fov = fov;
    _zNear = zNear;
    _zFar = zFar;
    _zNearFarther = zNearFarther;
    _zFarFarther = zFarFarther;
}

float FreeCamera::getFov() const {
    return _fov;
}
void FreeCamera::setFov(float fov) {
    _fov = fov;
}

void FreeCamera::updateAspect() {
    if (Event::winWidth != 0 && Event::winHeight != 0) {
        _aspect = (float)Event::winWidth / (float)Event::winHeight;
    }
}

void FreeCamera::initDirVectors() {
    dirRight = vec4(_initialDirRight, 0.f) * rotation;
    dirUp = vec4(_initialDirUp, 0.f) * rotation;
    dirForward = vec4(_initialDirForward, 0.f) * rotation;
}

void FreeCamera::rotateRelative(float rightAxisAngle, float upAxisAngle, float forwardAxisAngle) {
    rotation = glm::rotate(rotation, rightAxisAngle, dirRight);
    rotation = glm::rotate(rotation, upAxisAngle, dirUp);
    rotation = glm::rotate(rotation, -forwardAxisAngle, dirForward);

    initDirVectors();
}
void FreeCamera::moveRelative(double rightOffset, double upOffset, double forwardOffset) {
    position += dvec3(dirRight) * rightOffset + dvec3(dirUp) * upOffset + dvec3(dirForward) * forwardOffset;
}

void FreeCamera::passToShader(const Shader& shader, bool doNotPassPosition) {
    mat4 projection = glm::perspective(_fov, _aspect, _zNear, _zFar);
    mat4 view = rotation;
    if (!doNotPassPosition) {
        view *= glm::translate(mat4(1.f), -vec3(position));
    }
    
    shader.setMat4f("proj", projection);
    shader.setMat4f("view", view);
}

void FreeCamera::passToShaderFarther(const Shader& shader, bool doNotPassPosition) {
    mat4 projection = glm::perspective(_fov, _aspect, _zNearFarther, _zFarFarther);
    mat4 view = rotation;
    if (!doNotPassPosition) {
        view *= glm::translate(mat4(1.f), -vec3(position));
    }
    
    shader.setMat4f("proj", projection);
    shader.setMat4f("view", view);
}