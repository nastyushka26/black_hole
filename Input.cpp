#include "Input.h"

void Input::init(HWND h) {
    hWnd = h;
    GetCursorPos(&lastMousePos); // запоминаем начальную позицию
}

void Input::update() {
    // В конце кадра мы должны сбросить дельту мыши, чтобы она не копилась,
    // если пользователь не двигал мышью.
    mouseDeltaX = 0.0f;
    mouseDeltaY = 0.0f;

    // Сбрасываем флаги "была нажата", чтобы wasKeyPressed работал только один кадр.
    // (В данном подходе мы просто обнуляем массив, так как события приходят асинхронно)
    keysPressed.fill(false);
}

void Input::onMouseMove(LPARAM lParam) {
    // LOWORD(lParam) contains the hit-test code. 
        // HTCLIENT means the pointer is inside the client area.
    //if (LOWORD(lParam) == HTCLIENT)
    //{
    //    // Hide the cursor by setting it to NULL
    //    SetCursor(NULL);
    //    return; /*TRUE*/; // Return TRUE to indicate we handled the message
    //}
    //if (!mouseCaptured) return;

    // Извлекаем координаты X и Y из lParam
    int x = LOWORD(lParam);
    int y = HIWORD(lParam);

    // Считаем разницу с прошлым кадром
    mouseDeltaX += static_cast<float>(x - lastMousePos.x);
    mouseDeltaY += static_cast<float>(y - lastMousePos.y);

    // ВАЖНО: Чтобы курсор не уперся в край экрана, мы возвращаем его в центр окна
    RECT rect;
    GetClientRect(hWnd, &rect);
    POINT center = { (rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2 };
    ClientToScreen(hWnd, &center);
    SetCursorPos(center.x, center.y);

    // И обновляем lastMousePos на центр, так как мы только что туда телепортировали курсор
    lastMousePos = center;
}

void Input::captureMouse(bool capture) {
    if (capture) {
        ShowCursor(FALSE);
        SetCapture(hWnd);

        // Инициализируем центр
        RECT rect;
        GetClientRect(hWnd, &rect);
        POINT center = { (rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2 };
        ClientToScreen(hWnd, &center);
        SetCursorPos(center.x, center.y);
        lastMousePos = center;
    }
    else {
        ShowCursor(TRUE);
        ReleaseCapture();
    }
    mouseCaptured = capture;
}

bool Input::isKeyDown(int vk) {
    return vk >= 0 && vk < 256 && keysDown[vk];
}

bool Input::wasKeyPressed(int vk) {
    return vk >= 0 && vk < 256 && keysPressed[vk];
}

// processing will be added later
void Input::onKeyDown(WPARAM key) {
    if (key < 256) {
        // Если клавиша не была нажата ранее, значит это новое нажатие в этом кадре
        if (!keysDown[key]) {
            keysPressed[key] = true;
        }
        keysDown[key] = true;
    }
	switch (key) {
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
void Input::onKeyUp(WPARAM key) {
    if (key < 256) {
        keysDown[key] = false;
    }
    switch (key) {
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