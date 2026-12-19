#include "ui.h"
#include <vector>
#include <fstream>
#include <cmath>
#include <nlohmann/json.hpp>

std::string FormatString(std::string str, const std::string& placeholder, const std::string& value) {
    size_t pos = str.find(placeholder);
    if (pos != std::string::npos) {
        str.replace(pos, placeholder.length(), value);
    }
    return str;
}

static void PushStartButtonColors() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.7f, 0.3f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.9f, 0.5f, 0.1f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
}
static void PopStartButtonColors() { ImGui::PopStyleColor(4); }

void DrawWelcomeScreen(AppState& state, AppSettings& settings, Camera& camera, Input* input, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_Always);
    ImGui::Begin("Welcome", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
    ImGui::SetWindowFontScale(1.8f);
    ImGui::Text("%s", loc.t("welcome.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();

    ImGui::Text("%s", loc.t("welcome.subtitle").c_str());
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextWrapped("%s", loc.t("welcome.description").c_str());
    ImGui::Spacing();
    ImGui::TextWrapped("%s", loc.t("welcome.note").c_str());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    auto langs = loc.getAvailableLanguages();
    static int currentLangIdx = 0;
    if (settings.language >= 0 && settings.language < static_cast<int>(langs.size())) {
        currentLangIdx = settings.language;
    }

    if (!langs.empty() && ImGui::BeginCombo(loc.t("welcome.language_label").c_str(), langs[currentLangIdx].second.c_str())) {
        for (int i = 0; i < static_cast<int>(langs.size()); i++) {
            bool isSelected = (currentLangIdx == i);
            if (ImGui::Selectable(langs[i].second.c_str(), isSelected)) {
                currentLangIdx = i;
                settings.language = i;
                loc.setLanguage(langs[i].first);
                SaveSettings(settings);
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::Spacing();
    ImGui::Spacing();

    float halfWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
    float buttonHeight = 50.0f;

    PushStartButtonColors();
    if (ImGui::Button(loc.t("welcome.btn_start").c_str(), ImVec2(halfWidth, buttonHeight))) {
        camera.reset();
        settings.isApproachMode = false;
        state = AppState::GAMEPLAY;
        input->captureMouse(true);
    }
    PopStartButtonColors();

    ImGui::SameLine();
    if (ImGui::Button(loc.t("welcome.btn_help").c_str(), ImVec2(halfWidth, buttonHeight))) {
        state = AppState::HELP_SCREEN;
    }

    if (ImGui::Button(loc.t("welcome.btn_settings").c_str(), ImVec2(halfWidth, buttonHeight))) {
        state = AppState::SETTINGS_SCREEN;
    }
    ImGui::SameLine();
    if (ImGui::Button(loc.t("welcome.btn_exit").c_str(), ImVec2(halfWidth, buttonHeight))) {
        PostQuitMessage(0);
    }

    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 30);
    std::string versionStr = FormatString(loc.t("welcome.version"), "{version}", "1.0.0");
    ImGui::TextDisabled("%s", versionStr.c_str());
    ImGui::End();
}

void DrawHelpScreen(AppState& state, AppSettings& settings, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    float margin = 25.0f;
    ImVec2 helpSize = ImVec2(io.DisplaySize.x - margin * 2, io.DisplaySize.y - margin * 2);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(helpSize, ImGuiCond_Always);
    ImGui::Begin("Help", nullptr,
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("%s", loc.t("help.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();

    // Прокручивается только текст вкладки, кнопка «Назад» остаётся внизу
    const ImVec2 textSize(0.0f, -60.0f);

    if (ImGui::BeginTabBar("HelpTabs")) {
        if (ImGui::BeginTabItem(loc.t("help.tabs.model").c_str())) {
            ImGui::BeginChild("HelpText", textSize);
            ImGui::Spacing();
            for (const auto& p : loc.tArray("help.model.paragraphs")) {
                ImGui::TextWrapped("%s", p.c_str());
                ImGui::Spacing();
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.controls").c_str())) {
            ImGui::BeginChild("HelpText", textSize);
            ImGui::Spacing();
            for (int i = 0; i < 8; i++) {
                std::string key = "help.controls.items." + std::to_string(i) + ".keys";
                std::string action = "help.controls.items." + std::to_string(i) + ".action";
                if (loc.t(key) != key) {
                    ImGui::BulletText("%s - %s", loc.t(key).c_str(), loc.t(action).c_str());
                }
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.approach").c_str())) {
            ImGui::BeginChild("HelpText", textSize);
            ImGui::Spacing();
            for (const auto& p : loc.tArray("help.approach.paragraphs")) {
                ImGui::TextWrapped("%s", p.c_str());
                ImGui::Spacing();
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.glossary").c_str())) {
            ImGui::BeginChild("HelpText", textSize);
            ImGui::Spacing();
            for (int i = 0; i < 20; i++) {
                std::string termKey = "help.glossary.terms." + std::to_string(i) + ".term";
                std::string defKey = "help.glossary.terms." + std::to_string(i) + ".definition";
                if (loc.t(termKey) != termKey) {
                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "%s", loc.t(termKey).c_str());
                    ImGui::TextWrapped("%s", loc.t(defKey).c_str());
                    ImGui::Spacing();
                }
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.sources").c_str())) {
            ImGui::BeginChild("HelpText", textSize);
            ImGui::Spacing();
            for (const auto& s : loc.tArray("help.sources.items")) {
                ImGui::TextWrapped("- %s", s.c_str());
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 60);
    if (ImGui::Button(loc.t("common.btn_back").c_str(), ImVec2(150, 40))) {
        state = AppState::WELCOME_SCREEN;
    }
    ImGui::End();
}

void DrawSettingsScreen(AppState& state, AppSettings& settings, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(700, 500), ImGuiCond_Always);
    ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("%s", loc.t("settings.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();
    ImGui::Spacing();

    auto langs = loc.getAvailableLanguages();
    static int currentLangIdx = 0;
    if (settings.language >= 0 && settings.language < static_cast<int>(langs.size())) {
        currentLangIdx = settings.language;
    }

    if (!langs.empty() && ImGui::BeginCombo(loc.t("settings.language").c_str(), langs[currentLangIdx].second.c_str())) {
        for (int i = 0; i < static_cast<int>(langs.size()); i++) {
            bool isSelected = (currentLangIdx == i);
            if (ImGui::Selectable(langs[i].second.c_str(), isSelected)) {
                currentLangIdx = i;
                settings.language = i;
                loc.setLanguage(langs[i].first);
                SaveSettings(settings);
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    if (ImGui::SliderFloat(loc.t("settings.mouse_sensitivity").c_str(), &settings.mouseSensitivity, 0.1f, 3.0f, "%.1f")) {
        SaveSettings(settings);
    }
    if (ImGui::Checkbox(loc.t("settings.invert_y").c_str(), &settings.invertY)) {
        SaveSettings(settings);
    }
    if (ImGui::Checkbox(loc.t("settings.hud").c_str(), &settings.showHUD)) {
        SaveSettings(settings);
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", loc.t("settings.saved").c_str());

    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 60);
    if (ImGui::Button(loc.t("common.btn_back").c_str(), ImVec2(150, 40))) {
        state = AppState::WELCOME_SCREEN;
    }
    ImGui::SameLine();
    if (ImGui::Button(loc.t("settings.btn_reset").c_str(), ImVec2(200, 40))) {
        settings.mouseSensitivity = 1.0f;
        settings.invertY = false;
        settings.showHUD = true;
        SaveSettings(settings);
    }
    ImGui::End();
}

void DrawGameplayHUD(const Camera& camera, const AppSettings& settings, AppState& state, Input* input, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();

    if (settings.showHUD) {
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
        ImGui::Begin("Info", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);

        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "%s", loc.t("main.hud.title").c_str());
        ImGui::Separator();

        float dist = glm::length(camera.position);
        float r_ph = 1.5f * camera.rs;
        float r_isco = 3.0f * camera.rs;
        float r_shadow = 2.598f * camera.rs;
        float timeDilation = (dist > camera.rs) ? std::sqrt(1.0f - camera.rs / dist) : 0.0f;
        ImGui::Text("%s: %.2f rs", loc.t("main.hud.distance").c_str(), dist);
        ImGui::Text("%s: 2.953*10^8 km", loc.t("main.hud.rs").c_str());
        ImGui::Text("%s: %.2f rs", loc.t("main.hud.rph").c_str(), r_ph);
        ImGui::Text("%s: %.2f rs", loc.t("main.hud.risco").c_str(), r_isco);
        ImGui::Text("%s: %.2f rs", loc.t("main.hud.shadow").c_str(), r_shadow);
        ImGui::Text("%s: %.1f", loc.t("main.hud.fps").c_str(), io.Framerate);

        ImGui::Separator();
        ImGui::Text("%s: %.1f s", loc.t("main.hud.proper_time").c_str(), camera.properTime);
        ImGui::Text("%s: %.1f s", loc.t("main.hud.coordinate_time").c_str(), camera.coordinateTime);
        ImGui::Text("%s: %.3f", loc.t("main.hud.dilation").c_str(), timeDilation);
        ImGui::Text("%s: %.2f", loc.t("main.hud.time_ratio").c_str(),
            (camera.properTime > 0.0f) ? (camera.coordinateTime / camera.properTime) : 1.0f);

        ImGui::Separator();
        if (camera.isFalling) {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "%s", loc.t("main.hud.approach_on").c_str());
        }
        else {
            ImGui::TextDisabled("%s", loc.t("main.hud.approach_off").c_str());
        }

        ImGui::End();
    }
    // Сообщение при пересечении горизонта событий
    if (camera.crossedHorizon && !camera.reachedSingularity) {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.25f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::Begin("HorizonAlert", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs);
        ImGui::SetWindowFontScale(1.4f);
        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "%s", loc.t("messages.I_HORIZON_CROSSED").c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::End();
    }
    // Нижняя панель подсказок
    ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - 50.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, 50.0f), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.6f));
    ImGui::Begin("Hints", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::SetCursorPosY(15.0f);
    ImGui::SetCursorPosX(20.0f);
    ImGui::Text("%s", loc.t("main.first_hint").c_str());
    ImGui::End();
    ImGui::PopStyleColor();
    if (input->wasKeyPressed(VK_ESCAPE)) {
        state = AppState::PAUSE_MENU;
        input->captureMouse(false);
    }
}
void DrawSimulationComplete(AppState& state, AppSettings& settings, Camera& camera, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
        ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Complete", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings);
    ImGui::SetWindowFontScale(1.6f);
    ImGui::TextWrapped("%s", loc.t("messages.I_SIMULATION_COMPLETE").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_main_menu").c_str(), ImVec2(220, 40))) {
        camera.reset();
        settings.isApproachMode = false;
        state = AppState::WELCOME_SCREEN;
    }
    ImGui::SameLine();
    if (ImGui::Button(loc.t("main.pause.btn_exit").c_str(), ImVec2(220, 40))) {
        PostQuitMessage(0);
    }
    ImGui::End();
}
void DrawPauseMenu(AppState& state, AppSettings& settings, Camera& camera, Input* input, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Paused", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("%s", loc.t("main.pause.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();
    ImGui::Spacing();
    std::string approachStr = settings.isApproachMode
        ? loc.t("main.pause.btn_approach_off")
        : loc.t("main.pause.btn_approach_on");
    float maxTextWidth = ImGui::CalcTextSize(approachStr.c_str()).x;
    float buttonWidth = maxTextWidth + 40.0f;
    if (buttonWidth < 200.0f) buttonWidth = 200.0f;
    if (ImGui::Button(loc.t("main.pause.btn_resume").c_str(), ImVec2(buttonWidth, 40))) {
        state = AppState::GAMEPLAY;
        input->captureMouse(true);
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_help").c_str(), ImVec2(buttonWidth, 40))) {
        state = AppState::HELP_SCREEN;
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_settings").c_str(), ImVec2(buttonWidth, 40))) {
        state = AppState::SETTINGS_SCREEN;
    }
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.3f, 0.4f, 1.0f));
    if (ImGui::Button(approachStr.c_str(), ImVec2(buttonWidth, 40))) {
        settings.isApproachMode = !settings.isApproachMode;
        camera.approachModeEnabled = settings.isApproachMode;
        SaveSettings(settings);
    }
    ImGui::PopStyleColor();
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_main_menu").c_str(), ImVec2(buttonWidth, 40))) {
        camera.reset();
        settings.isApproachMode = false;
        state = AppState::WELCOME_SCREEN;
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_exit").c_str(), ImVec2(buttonWidth, 40))) {
        PostQuitMessage(0);
    }
    ImGui::End();
}
void SaveSettings(const AppSettings& settings) {
    nlohmann::json j;
    j["language"] = settings.language;
    j["mouseSensitivity"] = settings.mouseSensitivity;
    j["invertY"] = settings.invertY;
    j["showHUD"] = settings.showHUD;
    j["isApproachMode"] = settings.isApproachMode;
    std::ofstream file("config.json");
    if (file.is_open()) {
        file << j.dump(4);
        file.close();
    }
}
void LoadSettings(AppSettings& settings) {
    std::ifstream file("config.json");
    if (file.is_open()) {
        try {
            nlohmann::json j;
            file >> j;
            settings.language = j.value("language", 0);
            settings.mouseSensitivity = j.value("mouseSensitivity", 1.0f);
            settings.invertY = j.value("invertY", false);
            settings.showHUD = j.value("showHUD", true);
            settings.isApproachMode = false; // При запуске приложения режим сближения всегда выключен
        }
        catch (...) {
        }
        file.close();
    }
}