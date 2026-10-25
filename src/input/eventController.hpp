#ifndef EVENT_CONTROLLER_HPP
#define EVENT_CONTROLLER_HPP

#include <glad\glad.h>
#include <GLFW\glfw3.h>

class Event
{
	Event() = delete;

	inline static bool cursolLockedPrev{};

	inline static int mouseScrollLast{};

	inline static int mousePosXLast{}, mousePosYLast{};

public:
	inline static int winWidth{}, winHeight{};

	inline static bool cursolLocked{};

	inline static int mousePosX{}, mousePosY{};

	inline static int mouseScroll{};
	inline static bool mouseScrollUp{};
	inline static bool mouseScrollDown{};

	inline static bool mouseButtonHold[GLFW_MOUSE_BUTTON_LAST];
	inline static bool mouseButtonPressed[GLFW_MOUSE_BUTTON_LAST];
	inline static bool mouseButtonReleased[GLFW_MOUSE_BUTTON_LAST];

	inline static bool keyHold[GLFW_KEY_LAST];
	inline static bool keyPressed[GLFW_KEY_LAST];
	inline static bool keyReleased[GLFW_KEY_LAST];

	static void init(int width, int height);
	static void update(GLFWwindow* window);
	static void updateCursor(GLFWwindow* window);

	static int getMouseShiftX();
	static int getMouseShiftY();
};

#endif