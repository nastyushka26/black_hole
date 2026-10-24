#pragma once
#include <windows.h>

class Input {
public:
	// constructor for input handler
	Input(HWND hWnd);

	float getMouseDeltaX() {
		return this->mouseDeltaX;
	}

	float getMouseDeltaY() {
		return this->mouseDeltaY;
	}

	// prototypes of input processing functions
	void onKeyDown(WPARAM wParam);
	void onKeyUp(WPARAM wParam);
	void onMouseMove(WPARAM wParam, LPARAM lParam);
	void onMouseWheel(WPARAM wParam);

private:
	HWND hWnd = nullptr;
	float moveSpeed = 0.0f;
	float mouseDeltaX = 0.0f, mouseDeltaY = 0.0f;
};