#include "eventController.hpp"

void Event::init(int width, int height) {
	for (int buttonCode = 0; buttonCode < GLFW_MOUSE_BUTTON_LAST; buttonCode++) {
		mouseButtonHold[buttonCode] = 0;
		mouseButtonPressed[buttonCode] = 0;
		mouseButtonReleased[buttonCode] = 0;
	}

	for (int i = 0; i < GLFW_KEY_LAST; i++)
	{
		keyHold[i] = 0;
		keyPressed[i] = 0;
		keyReleased[i] = 0;
	}

	winWidth = width;
	winHeight = height;
}

void Event::update(GLFWwindow* window)
{
	double mcPosX, mcPosY;
	glfwGetCursorPos(window, &mcPosX, &mcPosY);
	mousePosX = (int)mcPosX;
	mousePosY = (int)mcPosY;

	if (mouseScroll > mouseScrollLast)
		mouseScrollUp = true;
	else
		mouseScrollUp = false;

	if (mouseScroll < mouseScrollLast)
		mouseScrollDown = true;
	else
		mouseScrollDown = false;

	mouseScrollLast = mouseScroll;

	for (int buttonCode = 0; buttonCode < GLFW_MOUSE_BUTTON_LAST; buttonCode++) {
		mouseButtonPressed[buttonCode] = !(bool)mouseButtonHold[buttonCode] && (bool)glfwGetMouseButton(window, buttonCode);
		mouseButtonReleased[buttonCode] = (bool)mouseButtonHold[buttonCode] && !(bool)glfwGetMouseButton(window, buttonCode);
		mouseButtonHold[buttonCode] = (bool)glfwGetMouseButton(window, buttonCode);
	}

	for (int keyCode = 0; keyCode < GLFW_KEY_LAST; keyCode++) {
		keyPressed[keyCode] = !(bool)keyHold[keyCode] && (bool)glfwGetKey(window, keyCode);
		keyReleased[keyCode] = (bool)keyHold[keyCode] && !(bool)glfwGetKey(window, keyCode);
		keyHold[keyCode] = (bool)glfwGetKey(window, keyCode);
	}
}

void Event::updateCursor(GLFWwindow* window) {
	if (cursolLocked != cursolLockedPrev) {
		cursolLockedPrev = cursolLocked;
		if (cursolLocked) {
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		} else {
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
		}
	}

	if (cursolLocked) {
		glfwSetCursorPos(window, winWidth / 2, winHeight / 2);
		mousePosX = winWidth / 2;
		mousePosY = winHeight / 2;
	}

	mousePosXLast = mousePosX;
	mousePosYLast = mousePosY;
}

int Event::getMouseShiftX() {
	return mousePosX - mousePosXLast;
}
int Event::getMouseShiftY() {
	return mousePosY - mousePosYLast;
}