#pragma once

#include <GLFW/glfw3.h>
#include <functional>
#include <map>

class GLFW
{
	GLFWwindow* window = nullptr;

	bool needsRedraw = false;

	static void WindowRefreshCallback(GLFWwindow* window)
	{
		GLFW* glfw = static_cast<GLFW*>(glfwGetWindowUserPointer(window));
		glfw->SetNeedsRedraw();
	}

	std::map<int, bool> keyStates;

public:
	GLFW(int width, int height)
	{
		if (glfwInit() == GLFW_TRUE)
		{
			window = glfwCreateWindow(width, height, "Test", nullptr, nullptr);
			if (window)
			{
				glfwSetWindowUserPointer(window, this);
				glfwSetWindowRefreshCallback(window, WindowRefreshCallback);
				glfwMakeContextCurrent(window);
			}
		}
	}

	bool NeedsRedraw() const { return needsRedraw; }
	void SetNeedsRedraw() { needsRedraw = true; }

	int RunLoop(std::function<void(GLFW& glfw, int, int)> renderFun)
	{
		if (!window)
			return -1;

		while (!glfwWindowShouldClose(window) && glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS)
		{
			int width, height;
			glfwGetWindowSize(window, &width, &height);
			renderFun(*this, width, height);
			if (needsRedraw)
			{
				needsRedraw = false;
				glfwSwapBuffers(window);
			}
			glfwWaitEvents();
		}

		return 0;
	}

	bool KeyPressed(int key)
	{
		bool isPressed = glfwGetKey(window, key) == GLFW_PRESS;
		bool wasPressed = keyStates[key];

		keyStates[key] = isPressed;

		return isPressed && !wasPressed;
	}
};
