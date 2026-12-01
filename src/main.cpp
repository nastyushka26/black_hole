#include <glad/glad.h>
//#include <Windows.h>
#include <dwmapi.h> // for dark mode
#include <chrono>
#include "Input.h"
#include "Shader.h"
#include "Quad.h"
#include "Camera.h"
#include <algorithm>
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

	// МЕНЯЮ - ЗАХВАТ ТОЛЬКО ПО КЛИКУ НА ОКНО
	/*hInput->captureMouse(true);*/

	LARGE_INTEGER frequency, lastTime, currentTime;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&lastTime);

	// Main cycle
	MSG msg = {};
	/*auto lastTime = std::chrono::high_resolution_clock::now();*/
	{   // here maybe need while with PeekMessageW
		while (msg.message != WM_QUIT) {
			if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
				TranslateMessage(&msg);
				DispatchMessageW(&msg);
			}
			else {
				// rendering is here

				// --- 1. Расчет времени кадра (DeltaTime) ---
				/*QueryPerformanceCounter(&currentTime);
				float deltaTime = static_cast<float>(currentTime.QuadPart - lastTime.QuadPart) / frequency.QuadPart;
				lastTime = currentTime;*/

				// Защита от скачков (например, при перетаскивании окна)
				/*if (deltaTime > 0.1f) deltaTime = 0.1f;*/

				// Вывод FPS в заголовок окна (раз в 30 кадров, чтобы не мигало)
				/*static int frameCount = 0;
				static float timeAccumulator = 0.0f;
				timeAccumulator += deltaTime;
				frameCount++;
				if (timeAccumulator >= 0.5f) {
					char title[128];
					sprintf_s(title, "Black Hole modelling | FPS: %.1f", frameCount / timeAccumulator);
					SetWindowTextA(hWnd, title);
					frameCount = 0;
					timeAccumulator = 0.0f;
				}*/

				


				QueryPerformanceCounter(&currentTime);
				float deltaTime = static_cast<float>(
					currentTime.QuadPart - lastTime.QuadPart
					) / static_cast<float>(frequency.QuadPart);
				lastTime = currentTime;
				deltaTime = std::clamp(deltaTime, 0.001f, 0.05f);

				// HUD в заголовке окна
				static float hudTimer = 0.0f;
				hudTimer += deltaTime;
				if (hudTimer > 0.1f) { // обновляем 10 раз в секунду
					char title[256];
					float dist = glm::length(camera.position);

					// Координатное время (t) - для демонстрации замедления
					// В реальности оно зависит от r, но мы покажем просто время с начала
					static float coordTime = 0.0f;
					if (camera.isFalling) coordTime += deltaTime;

					sprintf_s(title, "Black Hole | r = %.2f rs | FPS: %.1f | t = %.1f s",
						dist, 1.0f / deltaTime, coordTime);
					SetWindowTextA(hWnd, title);
					hudTimer = 0.0f;
				}

				// 1. Обновляем камеру (передаем ввод)
				camera.update(hInput, deltaTime);
				if (hInput->wasKeyPressed(VK_ESCAPE)) {
					hInput->captureMouse(false); // Только отпускаем мышь, не закрываем окно!
				}

				// Рендер
				glViewport(0, 0, winWidth, winHeight);
				glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Черный фон для космоса
				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				// 3. Считаем матрицы
				glm::mat4 view = camera.getViewMatrix();
				glm::mat4 proj = camera.getProjectionMatrix((float)winWidth / winHeight);
				glm::mat4 invViewProj = glm::inverse(proj * view);

				static int debugCounter = 0;
				if (debugCounter++ % 60 == 0) {
					char buf[128];
					sprintf_s(buf, "Camera dist: %.2f\n", glm::length(camera.position));
					OutputDebugStringA(buf);
				}

				// 4. Передаем в шейдер и рисуем
				shader.use();
				shader.setMat4("u_invViewProj", invViewProj);
				shader.setVec3("u_cameraPos", camera.position);
				// Передаем расстояние до центра (для эффекта сжатия)
				shader.setFloat("u_cameraDistToCenter", glm::length(camera.position));
				shader.setFloat("u_rs", camera.rs); // Передаем радиус Шварцшильда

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

	case WM_LBUTTONDOWN: {
		// При клике по окну — захватываем мышь
		hInput->captureMouse(true);
		return 0;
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
			if (hInput->isMouseCaptured()) {
				// Если мышь захвачена, прячем курсор
				SetCursor(NULL);
			}
			else {
				// Если мышь не захвачена, показываем стрелку
				SetCursor(LoadCursor(NULL, IDC_ARROW));
			}
			return TRUE; // Говорим Windows, что мы сами обработали курсор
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