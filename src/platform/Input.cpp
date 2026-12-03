#include "Input.h"
#include <imgui.h>

void Input::init(HWND h) {
    hWnd = h;
    // Запоминаем позицию в клиентских координатах, а не экранных
    POINT p;
    GetCursorPos(&p);
    ScreenToClient(hWnd, &p);
    lastMousePos = p;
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
    /*OutputDebugStringA("WM_MOUSEMOVE пришел!\n");
    char buf[64];
    sprintf_s(buf, "captured: %d\n", mouseCaptured ? 1 : 0);
    OutputDebugStringA(buf);*/
    if (!mouseCaptured) 
        return; // Если мышь не захвачена - игнорируем

    // Если ImGui захватил мышь (окно ImGui находится под курсором)
    if (ImGui::GetIO().WantCaptureMouse) 
        return;
    // Получаем координаты относительно клиентской области окна
    int x = LOWORD(lParam);
    int y = HIWORD(lParam);

    // Считаем разницу
    float dx = static_cast<float>(x - lastMousePos.x);
    float dy = static_cast<float>(y - lastMousePos.y);

    // Защита от первого кадра / телепорта
    if (abs(dx) > 100 || abs(dy) > 100) {
        dx = 0; dy = 0;
    }

    mouseDeltaX += dx;
    mouseDeltaY += dy;

    // Возвращаем курсор в центр
    RECT rect;
    GetClientRect(hWnd, &rect);
    POINT center = { (rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2 };

    // Нам нужно передать координаты в экранные для SetCursorPos
    ClientToScreen(hWnd, &center);
    SetCursorPos(center.x, center.y);

    // И сохранить в lastMousePos КЛИЕНТСКИЕ координаты центра
    lastMousePos.x = (rect.right - rect.left) / 2;
    lastMousePos.y = (rect.bottom - rect.top) / 2;
}

void Input::captureMouse(bool capture) {
    if (capture) {
        // Прячем курсор
        while (ShowCursor(FALSE) >= 0) {}

        // Захватываем мышь
        SetCapture(hWnd);

        // Ставим курсор в центр окна
        RECT rect;
        GetClientRect(hWnd, &rect);
        POINT center = { (rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2 };
        ClientToScreen(hWnd, &center);
        SetCursorPos(center.x, center.y);

        // Запоминаем позицию (экранные координаты)
        lastMousePos = center;
    }
    else {
        // Показываем курсор
        while (ShowCursor(TRUE) < 0) {}

        // Отпускаем мышь
        ReleaseCapture();

        // Принудительно ставим стандартную стрелку, чтобы Windows не "забыла" про курсор
        SetCursor(LoadCursor(NULL, IDC_ARROW));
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