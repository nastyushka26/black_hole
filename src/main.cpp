#include <glad/glad.h>
#include <dwmapi.h>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include "Input.h"
#include "Shader.h"
#include "Quad.h"
#include "ui.h"
#include <imgui_impl_win32.h>
#include <imgui_impl_opengl3.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "opengl32.lib")

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#define DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 19

int winHeight = 720;
int winWidth = 1280;

LRESULT CALLBACK WindProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

HDC hdc = nullptr;
HGLRC hPaintContext = nullptr;

Input* hInput = nullptr;
Shader shader;
Quad quad;
Camera camera;

AppState currentState = AppState::WELCOME_SCREEN;
Localization g_loc;

int initOpenGL(HWND hWnd) {
    hdc = GetDC(hWnd);
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cDepthBits = 24;
    pfd.cColorBits = 32;

    int iPixelFormat = ChoosePixelFormat(hdc, &pfd);
    SetPixelFormat(hdc, iPixelFormat, &pfd);

    hPaintContext = wglCreateContext(hdc);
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

    if (hWnd == NULL) { return 0; }

    {
        BOOL userDarkMode = TRUE;
        HRESULT hResult = DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &userDarkMode, sizeof(userDarkMode));
        if (FAILED(hResult)) {
            DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &userDarkMode, sizeof(userDarkMode));
        }
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    if (initOpenGL(hWnd) == -1) {
        MessageBox(hWnd, L"Fail to load OpenGL loader", L"Fail", MB_OK);
        return -1;
    }

    if (!shader.compileFromFiles("shaders/quad.vert", "shaders/quad.frag")) {
        MessageBox(hWnd, L"Failed to compile shaders", L"Error", MB_OK);
        return -1;
    }
    quad.init();

    LARGE_INTEGER frequency, lastTime, currentTime;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&lastTime);

    AppSettings appSettings;
    LoadSettings(appSettings);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    const char* fontPath = "assets/fonts/segoeui.ttf";
    FILE* f = nullptr;
    if (fopen_s(&f, fontPath, "rb") == 0 && f) {
        fclose(f);
        io.Fonts->AddFontFromFileTTF(fontPath, 20.0f, NULL, io.Fonts->GetGlyphRangesCyrillic());
    }
    else {
        io.Fonts->AddFontDefault();
    }

    g_loc.loadAvailableLanguages("src/locales/");
    auto langs = g_loc.getAvailableLanguages();
    if (appSettings.language >= 0 && appSettings.language < static_cast<int>(langs.size())) {
        g_loc.setLanguage(langs[appSettings.language].first);
    }
    else {
        g_loc.setLanguage("en");
    }

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.WindowPadding = ImVec2(30, 30);
    style.FramePadding = ImVec2(15, 12);
    style.ItemSpacing = ImVec2(15, 15);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.08f, 0.12f, 0.98f);
    colors[ImGuiCol_Button] = ImVec4(0.12f, 0.15f, 0.22f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.18f, 0.22f, 0.30f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.08f, 0.10f, 0.15f, 1.00f);

    ImGui_ImplWin32_Init(hWnd);
    ImGui_ImplOpenGL3_Init("#version 430");

    MSG msg = {};
    bool isTitlePaused = false;

    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        else {
            QueryPerformanceCounter(&currentTime);
            float deltaTime = static_cast<float>(
                currentTime.QuadPart - lastTime.QuadPart
                ) / static_cast<float>(frequency.QuadPart);
            lastTime = currentTime;
            deltaTime = std::clamp(deltaTime, 0.001f, 0.05f);

            if (currentState == AppState::GAMEPLAY) {
                isTitlePaused = false;

                // Синхронизация настроек с камерой
                camera.sensitivity = appSettings.mouseSensitivity * 0.1f;
                camera.invertY = appSettings.invertY;
                camera.approachModeEnabled = appSettings.isApproachMode;

                if (hInput->wasKeyPressed('H')) {
                    appSettings.showHUD = !appSettings.showHUD;
                    SaveSettings(appSettings);
                }

                camera.update(hInput, deltaTime);

                if (camera.reachedSingularity) {
                    currentState = AppState::SIMULATION_COMPLETE;
                    hInput->captureMouse(false);
                }

                static float hudTimer = 0.0f;
                hudTimer += deltaTime;
                if (hudTimer > 0.1f) {
                    char title[256];
                    float dist = glm::length(camera.position);
                    sprintf_s(title, "Black Hole | r = %.2f rs | FPS: %.1f", dist, 1.0f / deltaTime);
                    SetWindowTextA(hWnd, title);
                    hudTimer = 0.0f;
                }

                if (hInput->wasKeyPressed(VK_ESCAPE)) {
                    currentState = AppState::PAUSE_MENU;
                    hInput->captureMouse(false);
                }
            }
            else {
                if (!isTitlePaused) {
                    SetWindowTextA(hWnd, "Black Hole | Paused");
                    isTitlePaused = true;
                }
            }

            glViewport(0, 0, winWidth, winHeight);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glm::mat4 view = camera.getViewMatrix();
            glm::mat4 proj = camera.getProjectionMatrix((float)winWidth / winHeight);
            glm::mat4 invViewProj = glm::inverse(proj * view);

            shader.use();
            shader.setMat4("u_invViewProj", invViewProj);
            shader.setVec3("u_cameraPos", camera.position);
            shader.setFloat("u_cameraDistToCenter", glm::length(camera.position));
            shader.setFloat("u_rs", camera.rs);

            quad.draw();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            switch (currentState) {
            case AppState::WELCOME_SCREEN:
                DrawWelcomeScreen(currentState, appSettings, camera, hInput, g_loc);
                break;
            case AppState::HELP_SCREEN:
                DrawHelpScreen(currentState, appSettings, g_loc);
                break;
            case AppState::SETTINGS_SCREEN:
                DrawSettingsScreen(currentState, appSettings, g_loc);
                break;
            case AppState::GAMEPLAY:
                DrawGameplayHUD(camera, appSettings, currentState, hInput, g_loc);
                break;
            case AppState::PAUSE_MENU:
                DrawPauseMenu(currentState, appSettings, camera, hInput, g_loc);
                break;
            case AppState::SIMULATION_COMPLETE:
                DrawSimulationComplete(currentState, appSettings, camera, g_loc);
                break;
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            SwapBuffers(hdc);
            hInput->update();
        }
    }

    quad.destroy();
    shader.destroy();
    return (int)msg.wParam;
}

LRESULT CALLBACK WindProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
        return true;

    switch (uMsg) {
    case WM_CREATE:
        initInput(hWnd);
        break;

    case WM_LBUTTONDOWN:
        if (!ImGui::GetIO().WantCaptureMouse && currentState == AppState::GAMEPLAY) {
            hInput->captureMouse(true);
        }
        return 0;

    case WM_SIZE: {
        int newWidth = LOWORD(lParam);
        int newHeight = HIWORD(lParam);
        if (newWidth > 0 && newHeight > 0 && hPaintContext != nullptr) {
            winHeight = newHeight;
            winWidth = newWidth;
            glViewport(0, 0, newWidth, newHeight);
        }
        break;
    }

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            if (hInput && hInput->isMouseCaptured()) {
                SetCursor(NULL);
            }
            else {
                SetCursor(LoadCursor(NULL, IDC_ARROW));
            }
            return TRUE;
        }
        break;

    case WM_KEYDOWN:
        if (hInput) hInput->onKeyDown(wParam);
        break;

    case WM_KEYUP:
        if (hInput) hInput->onKeyUp(wParam);
        break;

    case WM_MOUSEMOVE:
        if (hInput) hInput->onMouseMove(lParam);
        break;

    case WM_MOUSEWHEEL:
        if (hInput) hInput->onMouseWheel(wParam);
        break;

    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE && hInput) {
            hInput->captureMouse(false);
        }
        return 0;
    case WM_DESTROY:
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        if (hInput) {
            delete hInput;
            hInput = nullptr;
        }
        wglMakeCurrent(hdc, nullptr);
        wglDeleteContext(hPaintContext);
        ReleaseDC(hWnd, hdc);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(hWnd, uMsg, wParam, lParam);
    }
    return 0;
}