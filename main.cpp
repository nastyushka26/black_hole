#include <glad/glad.h>
//#include <Windows.h>
#include <dwmapi.h> // for dark mode
#include <chrono>
#include "Input.h"
#include "Shader.h"
#include "Quad.h"
#include "Camera.h"
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "opengl32.lib")


#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#define DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 19

int winHeight = 720;
int winWidth = 1280;

LRESULT CALLBACK WindProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
HDC hdc = nullptr;
HGLRC hPaintContext = nullptr;

Input* hInput = nullptr;
Shader shader;
Quad quad;
Camera camera;

int initOpenGL(HWND hWnd) {
	// get device context for initialization of paint context
	hdc = GetDC(hWnd);
	// fill pixel format descriptor for device context
	PIXELFORMATDESCRIPTOR pfd = { };
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cDepthBits = 24;
	pfd.cColorBits = 32;
	/*pfd.iLayerType = PFD_MAIN_PLANE; not using*/
	// get pixel format descriptor
	int iPixelFormat = ChoosePixelFormat(hdc, &pfd);
	// set pixel format for device context
	SetPixelFormat(hdc, iPixelFormat, &pfd);

	// create paint context for drawing using opengl functions
	hPaintContext = wglCreateContext(hdc);
	// set paint context as current
	wglMakeCurrent(hdc, hPaintContext);

	if (!gladLoadGL()) {
		return -1;
	}

	return 0;
}

int initInput(HWND hWnd) {
	if (hWnd) {
		hInput = new Input();
		hInput->init(hWnd);
		return 0;
	}
	return -1;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
	WNDCLASS winClass = {};
	winClass.lpfnWndProc = WindProc;
	winClass.hInstance = hInstance;
	winClass.lpszClassName = L"Main Window Class";
	winClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	winClass.hIcon = LoadIconW(NULL, IDI_APPLICATION);

	RegisterClass(&winClass);

	HWND hWnd = CreateWindowEx(
		0,
		L"Main Window Class",
		L"Black Hole modelling",
		WS_OVERLAPPEDWINDOW,
		85, 20,
		winWidth, winHeight,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	// failed to create an instance of window
	if (hWnd == NULL) { return 0; }

	{   // part of making system elements dark moded
		BOOL userDarkMode = TRUE;
		HRESULT hResult = DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &userDarkMode, sizeof(userDarkMode));
		if (FAILED(hResult)) {
			DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &userDarkMode, sizeof(userDarkMode));
		}
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	// initializtion of opengl context
	if (initOpenGL(hWnd) == -1) {
		MessageBox(hWnd, L"Fail to load OpenGL loader", L"Fail", MB_OK);
		
		return -1;
	}

	// Инициализация рендера
	if (!shader.compileFromFiles("shaders/quad.vert", "shaders/quad.frag")) {
		MessageBox(hWnd, L"Failed to compile shaders", L"Error", MB_OK);
		return -1;
	}
	quad.init();

	// ВАЖНО: Захватываем мышь ЗДЕСЬ, один раз при старте
	hInput->captureMouse(true);

	// Main cycle
	MSG msg = {};
	auto lastTime = std::chrono::high_resolution_clock::now();
	{   // here maybe need while with PeekMessageW
		while (msg.message != WM_QUIT) {
			if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
				TranslateMessage(&msg);
				DispatchMessageW(&msg);
			}
			else {
				// no messages in queue - can paint
				

				// rendering is here

				auto now = std::chrono::high_resolution_clock::now();
				float dt = std::chrono::duration<float>(now - lastTime).count();
				lastTime = now;
				// 1. Обновляем камеру (передаем ввод)
				// (Для этого метода нужен deltaTime, пока можем передать просто 0.016f, 
				// но лучше сделать таймер, как обсуждали ранее)
				// Временная диагностика
				static int frameCounter = 0;
				if (frameCounter++ % 60 == 0) { // раз в секунду (при 60 fps)
					char buf[256];
					sprintf_s(buf, "yaw: %.2f, pitch: %.2f, mouseDX: %.2f, mouseDY: %.2f\n",
						camera.yaw, camera.pitch,
						hInput->getMouseDeltaX(), hInput->getMouseDeltaY());
					OutputDebugStringA(buf);
				}
				
				camera.update(hInput, 0.016f);

				// 2. Очищаем экран
				glViewport(0, 0, winWidth, winHeight);
				glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				// 3. Считаем матрицы
				glm::mat4 view = camera.getViewMatrix();
				glm::mat4 proj = camera.getProjectionMatrix((float)winWidth / winHeight);
				glm::mat4 invViewProj = glm::inverse(proj * view);

				// 4. Передаем в шейдер и рисуем
				shader.use();
				shader.setMat4("u_invViewProj", invViewProj);
				shader.setVec3("u_cameraPos", camera.position);
				//shader.setVec3("u_cameraPos", camera.position); // Пока закомментируем, пока не добавили метод

				quad.draw();

				SwapBuffers(hdc);
				hInput->update(); // reset mouse deltas
			}
		}
	}

	// do it in wndProc WM_DESTROY
	// releasing contexts
	/*wglDeleteContext(hPaintContext);
	ReleaseDC(hWnd, hdc);*/
	quad.destroy(); 
	shader.destroy();
	return (int)msg.wParam;
}

LRESULT CALLBACK WindProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_CREATE: {
		initInput(hWnd);
		break;
	}

	case WM_SIZE: {
		int newWidth = LOWORD(lParam);
		int newHeight = HIWORD(lParam);
		if (newWidth > 0 && newHeight > 0 && hPaintContext != nullptr) {
			winHeight = newHeight;
			winWidth = newWidth;
			if (hPaintContext) {
				glViewport(0, 0, newWidth, newHeight);
			}
		}
		/*InvalidateRect(hWnd, NULL, FALSE);*/
		break;
	}

	case WM_SETCURSOR: {
		if (LOWORD(lParam) == HTCLIENT) {
			SetCursor(NULL);
			return TRUE;
		}
		break;
	}

	case WM_KEYDOWN: {
		hInput->onKeyDown(wParam);
		break;
	}

	case WM_KEYUP: {
		hInput->onKeyUp(wParam);
		break;
	}

	case WM_MOUSEMOVE: {
		hInput->onMouseMove(lParam);
		break;
	}

	case WM_MOUSEWHEEL: {
		hInput->onMouseWheel(wParam);
		break;
	}

	// return capturing of mouse when on window clicked
	case WM_ACTIVATE:
		if (LOWORD(wParam) == WA_INACTIVE) {
			hInput->captureMouse(false);
		}
		/*else {
			hInput->captureMouse(true); 
		}*/
		return 0;

	case WM_DESTROY:
		wglMakeCurrent(hdc, nullptr);
		// releasing contexts
		wglDeleteContext(hPaintContext);
		ReleaseDC(hWnd, hdc);
		PostQuitMessage(0);
		break;

	default:
		return DefWindowProcW(hWnd, uMsg, wParam, lParam);
	}
	return 0;
}