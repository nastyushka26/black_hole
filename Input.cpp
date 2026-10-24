#include "Input.h"

Input::Input(HWND hWnd) {
	this->hWnd = hWnd;
}

// processing will be added later
void Input::onKeyDown(WPARAM wParam) {
	switch (wParam) {
		// if pgUp or W is down - going forward
	case 'W': case VK_PRIOR: {

		break;
	}
	case 'A': case VK_HOME: {

		break;
	}
	case ('S' || VK_NEXT): {

		break;
	}
	case 'D': case VK_END: {

		break;
	}
	}
}

// processing will be added later
void Input::onKeyUp(WPARAM wParam) {
	switch (wParam) {
	// if pgUp or W is down - going forward
	case 'W': case VK_PRIOR: {

		break;
	}
	case 'A': case VK_HOME: {

		break;
	}
	case ('S' || VK_NEXT): {

		break;
	}
	case 'D': case VK_END: {

		break;
	}
	}
}

// processing will be added later
void Input::onMouseMove(WPARAM wParam, LPARAM lParam) {
	// LOWORD(lParam) contains the hit-test code. 
		// HTCLIENT means the pointer is inside the client area.
	if (LOWORD(lParam) == HTCLIENT)
	{
		// Hide the cursor by setting it to NULL
		SetCursor(NULL);
		return; /*TRUE*/; // Return TRUE to indicate we handled the message
	}
}

// processing will be added later
void Input::onMouseWheel(WPARAM wParam) {
	int delta = GET_WHEEL_DELTA_WPARAM(wParam);
	float counts = (float)(delta * moveSpeed * 2 / WHEEL_DELTA);
	// if shift key is pressed dowm while the wheel's rotations
	if ((wParam & 0xff) == MK_SHIFT) {
		// need to move vertically
		//posY += counts;
	}
	else {
		// horizontally
		//posX += counts;
	}
}