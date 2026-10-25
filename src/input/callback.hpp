#ifndef CALLBACK_HPP
#define CALLBACK_HPP

#include "eventController.hpp"

void frameBufferSizeCallback(GLFWwindow* window, int width, int height);
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

#endif