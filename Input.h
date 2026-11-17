#pragma once
#include <windows.h>
#include <array>

class Input {
public:
	// constructor for input handler
	void init(HWND h);

	void update();

	float getMouseDeltaX() {
		return this->mouseDeltaX;
	}

	float getMouseDeltaY() {
		return this->mouseDeltaY;
	}

	// prototypes of input processing functions
	void onKeyDown(WPARAM wParam);
	void onKeyUp(WPARAM wParam);
	void onMouseMove(LPARAM lParam);
	void onMouseWheel(WPARAM wParam);
	void captureMouse(bool capture);
	bool isKeyDown(int vk);
	bool wasKeyPressed(int vk);
	bool isMouseCaptured() const { return mouseCaptured; }

private:
	HWND hWnd = nullptr;
	bool mouseCaptured = false;
	float moveSpeed = 0.0f;

	POINT lastMousePos = { 0, 0 };
	float mouseDeltaX = 0.0f;
	float mouseDeltaY = 0.0f;

	std::array<bool, 256> keysDown{};
	std::array<bool, 256> keysPressed{};
};