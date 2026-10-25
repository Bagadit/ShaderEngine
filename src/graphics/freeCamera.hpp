#ifndef FREE_CAMERA_HPP
#define FREE_CAMERA_HPP

#include <glm.hpp>
#include <gtc\matrix_transform.hpp>

#include "..\input\eventController.hpp"
#include "shaderLoader.hpp"

using glm::vec3, glm::dvec3, glm::vec4, glm::mat4;

class FreeCamera {
private:
    float _zNear{ 0.1f }, _zFar{ 10.f };
    float _zNearFarther{ 10.f }, _zFarFarther{ 100.f };
    float _fov{ 1.2f };
    float _aspect{ 1.f };

    const vec3 _initialDirRight{ 1.f, 0.f, 0.f }, _initialDirUp{ 0.f, 1.f, 0.f }, _initialDirForward{ 0.f, 0.f, -1.f };

public:
    dvec3 position{};
    vec3 dirRight{ _initialDirRight }, dirUp{ _initialDirUp }, dirForward{ _initialDirForward };
    mat4 rotation{ mat4(1.f) };

    FreeCamera(float fov, float zNear, float zFar);
    FreeCamera(float fov, float zNear, float zFar, float zNearFarther, float zFarFarther);

    float getFov() const;
    void setFov(float fov);

    void updateAspect();

    void initDirVectors();

    void rotateRelative(float rightAxisAngle, float upAxisAngle, float forwardAxisAngle);
    void moveRelative(double rightOffset, double upOffset, double forwardOffset);

    void passToShader(const Shader& shader, bool doNotPassPosition = false);
    void passToShaderFarther(const Shader& shader, bool doNotPassPosition = false);
};

#endif