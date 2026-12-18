#pragma once
#include <imgui.h>
#include <glm/glm.hpp>
#include "Camera.h"
#include "localization.h"
#include <string>

enum class AppState {
    WELCOME_SCREEN,
    HELP_SCREEN,
    SETTINGS_SCREEN,
    GAMEPLAY,
    PAUSE_MENU,
    SIMULATION_COMPLETE
};

struct AppSettings {
    int language = 0; // 0 - EN, 1 - RU
    float mouseSensitivity = 1.0f;
    bool invertY = false;
    bool showHUD = true;
    bool isApproachMode = false;
};

std::string FormatString(std::string str, const std::string& placeholder, const std::string& value);

void DrawWelcomeScreen(AppState& state, AppSettings& settings, Camera& camera, Input* input, Localization& loc);
void DrawHelpScreen(AppState& state, AppSettings& settings, Localization& loc);
void DrawSettingsScreen(AppState& state, AppSettings& settings, Localization& loc);
void DrawGameplayHUD(const Camera& camera, const AppSettings& settings, AppState& state, Input* input, Localization& loc);
void DrawPauseMenu(AppState& state, AppSettings& settings, Camera& camera, Input* input, Localization& loc);
void DrawSimulationComplete(AppState& state, AppSettings& settings, Camera& camera, Localization& loc);
void SaveSettings(const AppSettings& settings);
void LoadSettings(AppSettings& settings);
