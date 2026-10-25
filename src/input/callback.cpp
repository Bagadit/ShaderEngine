#include <glad\glad.h>
#include <GLFW\glfw3.h>

#include "callback.hpp"

void frameBufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    Event::winWidth = width;
    Event::winHeight = height;
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    if (yoffset > 0)
        Event::mouseScroll++;
    if (yoffset < 0)
        Event::mouseScroll--;
}