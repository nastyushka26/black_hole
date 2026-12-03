#pragma once
#include <imgui.h>
#include <glm/glm.hpp>
#include "Camera.h"

// Перечисление состояний (если оно у вас в main.cpp, можно оставить там, 
// но лучше вынести сюда для чистоты)
enum class AppState {
    WELCOME_SCREEN,
    HELP_SCREEN,
    SETTINGS_SCREEN,
    GAMEPLAY,
    PAUSE_MENU
};

// Структура для хранения настроек (пригодится для JSON позже)
struct AppSettings {
    int language = 0; // 0 - EN, 1 - RU
    float mouseSensitivity = 1.0f;
    bool invertY = false;
    bool showHUD = true;
    bool isApproachMode = false;
};

// Функции отрисовки
void DrawWelcomeScreen(AppState& state, AppSettings& settings, Input* input);
void DrawHelpScreen(AppState& state, AppSettings& settings);
void DrawSettingsScreen(AppState& state, AppSettings& settings);
void DrawGameplayHUD(const Camera& camera, const AppSettings& settings, AppState& state, Input* input);
void DrawPauseMenu(AppState& state, AppSettings& settings, Input* input);