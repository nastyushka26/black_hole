#include "ui.h"
#include <vector>

// Вспомогательные функции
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

// Экраны
void DrawWelcomeScreen(AppState& state, AppSettings& settings, Input* input, Localization& loc) {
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

    // Локализованный выбор языка
    auto langs = loc.getAvailableLanguages();
    static int currentLangIdx = 0; // Индекс в списке доступных языков
    // Синхронизируем индекс с настройками (если язык был изменен в другом месте)
    if (settings.language >= 0 && settings.language < langs.size()) {
        currentLangIdx = settings.language;
    }

    if (ImGui::BeginCombo(loc.t("welcome.language_label").c_str(), langs[currentLangIdx].second.c_str())) {
        for (int i = 0; i < langs.size(); i++) {
            bool isSelected = (currentLangIdx == i);
            if (ImGui::Selectable(langs[i].second.c_str(), isSelected)) {
                currentLangIdx = i;
                settings.language = i;
                loc.setLanguage(langs[i].first); // Меняем язык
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
    std::string versionStr = FormatString(loc.t("welcome.version"), "{version}", "0.4.0");
    ImGui::TextDisabled("%s", versionStr.c_str());
    ImGui::End();
}

void DrawHelpScreen(AppState& state, AppSettings& settings, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(1000, 700), ImGuiCond_Always);
    ImGui::Begin("Help", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("%s", loc.t("help.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();

    if (ImGui::BeginTabBar("HelpTabs")) {
        if (ImGui::BeginTabItem(loc.t("help.tabs.model").c_str())) {
            ImGui::Spacing();
            auto paragraphs = loc.tArray("help.model.paragraphs");
            for (const auto& p : paragraphs) {
                ImGui::TextWrapped("%s", p.c_str());
                ImGui::Spacing();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.controls").c_str())) {
            ImGui::Spacing();
            // Управление можно парсить из массива объектов, но для простоты берем фиксированные ключи
            ImGui::BulletText("%s", loc.t("help.controls.items.0.keys").c_str());
            ImGui::BulletText("%s", loc.t("help.controls.items.1.keys").c_str());
            // для простоты можно вывести только Keys
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.approach").c_str())) {
            ImGui::Spacing();
            auto paragraphs = loc.tArray("help.approach.paragraphs");
            for (const auto& p : paragraphs) {
                ImGui::TextWrapped("%s", p.c_str());
                ImGui::Spacing();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.glossary").c_str())) {
            ImGui::Spacing();
            // Глоссарий (массив объектов term/definition) - выводим термин и определение
            auto terms = loc.tArray("help.glossary.terms"); // Упрощенно, если массив строк
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(loc.t("help.tabs.sources").c_str())) {
            ImGui::Spacing();
            auto sources = loc.tArray("help.sources.items");
            for (const auto& s : sources) {
                ImGui::BulletText("%s", s.c_str());
            }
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
    if (ImGui::BeginCombo(loc.t("settings.language").c_str(), langs[currentLangIdx].second.c_str())) {
        for (int i = 0; i < langs.size(); i++) {
            bool isSelected = (currentLangIdx == i);
            if (ImGui::Selectable(langs[i].second.c_str(), isSelected)) {
                currentLangIdx = i;
                settings.language = i;
                loc.setLanguage(langs[i].first);
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::SliderFloat(loc.t("settings.mouse_sensitivity").c_str(), &settings.mouseSensitivity, 0.1f, 3.0f, "%.1f");
    ImGui::Checkbox(loc.t("settings.invert_y").c_str(), &settings.invertY);
    ImGui::Checkbox(loc.t("settings.hud").c_str(), &settings.showHUD);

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
        ImGui::Text("%s: %.2f rs", loc.t("main.hud.distance").c_str(), dist);
        ImGui::Text("%s: 2.953*10^8 km", loc.t("main.hud.rs").c_str());
        ImGui::Text("%s: %.1f", loc.t("main.hud.fps").c_str(), io.Framerate);

        if (camera.isFalling) {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "%s", loc.t("main.hud.approach_on").c_str());
        }
        else {
            ImGui::TextDisabled("Approach mode: off"); 
        }
        ImGui::End();
    }

    // Нижняя панель подсказок
    ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - 50.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, 50.0f), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.6f)); // Темный полупрозрачный фон
    ImGui::Begin("Hints", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoFocusOnAppearing);

    ImGui::SetCursorPosY(15.0f); // Отступ сверху
    ImGui::SetCursorPosX(20.0f); // Отступ слева
    ImGui::Text("%s", loc.t("main.first_hint").c_str());

    ImGui::End();
    ImGui::PopStyleColor();

    if (input->wasKeyPressed(VK_ESCAPE)) {
        state = AppState::PAUSE_MENU;
        input->captureMouse(false);
    }
}

void DrawSimulationComplete(AppState& state, Localization& loc) {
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
        state = AppState::WELCOME_SCREEN;
        // тут при желании — сброс камеры и флагов
    }
    ImGui::SameLine();
    if (ImGui::Button(loc.t("main.pause.btn_exit").c_str(), ImVec2(220, 40))) {
        PostQuitMessage(0);
    }
    ImGui::End();
}

void DrawPauseMenu(AppState& state, AppSettings& settings, Input* input, Localization& loc) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Paused", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("%s", loc.t("main.pause.title").c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button(loc.t("main.pause.btn_resume").c_str(), ImVec2(200, 40))) {
        state = AppState::GAMEPLAY;
        input->captureMouse(true);
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_help").c_str(), ImVec2(200, 40))) {
        state = AppState::HELP_SCREEN;
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_settings").c_str(), ImVec2(200, 40))) {
        state = AppState::SETTINGS_SCREEN;
    }
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.3f, 0.4f, 1.0f));
    const char* approachText = settings.isApproachMode ?
        loc.t("main.pause.btn_approach_off").c_str() :
        loc.t("main.pause.btn_approach_on").c_str();

    if (ImGui::Button(approachText, ImVec2(200, 40))) {
        settings.isApproachMode = !settings.isApproachMode;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_main_menu").c_str(), ImVec2(200, 40))) {
        state = AppState::WELCOME_SCREEN;
    }
    ImGui::Spacing();
    if (ImGui::Button(loc.t("main.pause.btn_exit").c_str(), ImVec2(200, 40))) {
        PostQuitMessage(0);
    }
    ImGui::End();
}