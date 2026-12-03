#include "ui.h"

// ¬спомогательна€ функци€ дл€ стилизации кнопок Start
static void PushStartButtonColors() {
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.7f, 0.3f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.9f, 0.5f, 0.1f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
}
static void PopStartButtonColors() { ImGui::PopStyleColor(4); }

void DrawWelcomeScreen(AppState& state, AppSettings& settings, Input* input) {
	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_Always);
	ImGui::Begin("Welcome", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
	ImGui::SetWindowFontScale(1.8f);
	ImGui::Text("Black Hole Visualization");
	ImGui::SetWindowFontScale(1.0f);
	ImGui::PopStyleColor();

	ImGui::Text("A first-person journey to a black hole");
	ImGui::Separator();
	ImGui::Spacing();

	ImGui::TextWrapped("You are floating in open space in front of a supermassive black hole. Look around with the mouse and fly closer with WASD or the arrow keys. Everything you see - the black shadow, the glowing accretion disk and the distorted stars - is calculated in real time by tracing light rays through curved spacetime.");
	ImGui::Spacing();
	ImGui::TextWrapped("An educational visualization of a non-rotating (Schwarzschild) black hole. It is not a scientific simulator.");

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();

	const char* languages[] = { "English", "Russian" };
	ImGui::SetNextItemWidth(200);
	ImGui::Combo("Language", &settings.language, languages, IM_ARRAYSIZE(languages));

	ImGui::Spacing();
	ImGui::Spacing();

	float halfWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
	float buttonHeight = 50.0f;

	PushStartButtonColors();
	if (ImGui::Button("Start", ImVec2(halfWidth, buttonHeight))) {
		state = AppState::GAMEPLAY;
		input->captureMouse(true);
	}
	PopStartButtonColors();

	ImGui::SameLine();
	if (ImGui::Button("Help", ImVec2(halfWidth, buttonHeight))) {
		state = AppState::HELP_SCREEN;
	}

	if (ImGui::Button("Settings", ImVec2(halfWidth, buttonHeight))) {
		state = AppState::SETTINGS_SCREEN;
	}
	ImGui::SameLine();
	if (ImGui::Button("Exit", ImVec2(halfWidth, buttonHeight))) {
		PostQuitMessage(0);
	}

	ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 30);
	ImGui::TextDisabled("Version 0.4.0");
	ImGui::End();
}

void DrawHelpScreen(AppState& state, AppSettings& settings) {
	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(1000, 700), ImGuiCond_Always);
	ImGui::Begin("Help", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

	ImGui::SetWindowFontScale(1.5f);
	ImGui::Text("Help");
	ImGui::SetWindowFontScale(1.0f);
	ImGui::Separator();

	if (ImGui::BeginTabBar("HelpTabs")) {
		if (ImGui::BeginTabItem("What you see")) {
			ImGui::Spacing();
			ImGui::TextWrapped("The black hole in this program does not rotate and has a fixed mass of 100 million solar masses. Its event horizon has a radius of about 295 million km (about 2 AU - twice the distance from the Earth to the Sun). Nothing, not even light, can come back from inside this sphere.");
			ImGui::Spacing();
			ImGui::TextWrapped("The black disk in the centre is the shadow. It is about 2.6 times larger than the horizon itself, because gravity bends light and makes the black hole look bigger than it is.");
			ImGui::Spacing();
			ImGui::TextWrapped("The glowing ring around it is the accretion disk - hot gas spiralling into the black hole. It stretches from 3 to 20 horizon radii (about 6 to 39 AU) and is tilted 85∞ to your line of sight, so you see it almost edge-on.");
			ImGui::Spacing();
			ImGui::TextWrapped("Look above and below the shadow: the bright arc there is the far side of the disk, which is actually hidden behind the black hole. Gravity bends its light around the black hole towards you. This effect is called gravitational lensing.");
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Controls")) {
			ImGui::Spacing();
			ImGui::BulletText("Mouse - look around");
			ImGui::BulletText("W / S or Up / Down - move forward / backward");
			ImGui::BulletText("A / D or Left / Right - move sideways");
			ImGui::BulletText("Space / Ctrl - move up / down");
			ImGui::BulletText("H - toggle information panel");
			ImGui::BulletText("Esc - pause menu");
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Approach mode")) {
			ImGui::Spacing();
			ImGui::TextWrapped("In approach mode, you can fly close to the black hole and cross the event horizon. When you cross it, you will see the external universe shrink into a small bright ball behind you, and then fade to complete darkness as you approach the singularity.");
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Glossary")) {
			ImGui::Spacing();
			ImGui::TextWrapped("Event horizon: ...");
			ImGui::TextWrapped("Photon sphere: ...");
			ImGui::TextWrapped("Accretion disk: ...");
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Sources")) {
			ImGui::Spacing();
			ImGui::BulletText("Luminet (1979)");
			ImGui::BulletText("NASA Goddard");
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}

	ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 60);
	if (ImGui::Button("Back", ImVec2(150, 40))) {
		state = AppState::WELCOME_SCREEN;
	}
	ImGui::End();
}

void DrawSettingsScreen(AppState& state, AppSettings& settings) {
	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(700, 500), ImGuiCond_Always);
	ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

	ImGui::SetWindowFontScale(1.5f);
	ImGui::Text("Settings");
	ImGui::SetWindowFontScale(1.0f);
	ImGui::Separator();
	ImGui::Spacing();

	const char* languages[] = { "English", "Russian" };
	ImGui::Combo("Language", &settings.language, languages, IM_ARRAYSIZE(languages));

	ImGui::SliderFloat("Mouse sensitivity", &settings.mouseSensitivity, 0.1f, 3.0f, "%.1f");
	ImGui::Checkbox("Invert vertical axis", &settings.invertY);
	ImGui::Checkbox("Show information panel (HUD)", &settings.showHUD);

	ImGui::Spacing();
	ImGui::TextDisabled("Settings are saved automatically");

	ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 60);
	if (ImGui::Button("Back", ImVec2(150, 40))) {
		state = AppState::WELCOME_SCREEN;
	}
	ImGui::SameLine();
	if (ImGui::Button("Reset to defaults", ImVec2(200, 40))) {
		settings.mouseSensitivity = 1.0f;
		settings.invertY = false;
		settings.showHUD = true;
	}
	ImGui::End();
}

void DrawGameplayHUD(const Camera& camera, const AppSettings& settings, AppState& state, Input* input) {
	ImGuiIO& io = ImGui::GetIO();

	// ѕанель информации (если включена в настройках)
	if (settings.showHUD) {
		ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
		ImGui::Begin("Info", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);

		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Information [H]");
		ImGui::Separator();

		float dist = glm::length(camera.position);
		ImGui::Text("Distance: %.2f rs", dist);
		ImGui::Text("Horizon radius rs: 2.953*10^8 km");
		ImGui::Text("FPS: %.1f", io.Framerate);

		if (camera.isFalling) {
			ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "Approach mode: on");
		}
		else {
			ImGui::TextDisabled("Approach mode: off");
		}
		ImGui::End();
	}

	// Ќижн€€ панель подсказок
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 40.0f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::Begin("Hints", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
	ImGui::Text("Move the mouse to look around  Ј  W/S or ?/? Ч closer / away  Ј  A/D or ?/? Ч sideways  Ј  H Ч info panel  Ј  Esc Ч menu");
	ImGui::End();

	// ќбработка нажати€ Esc
	if (input->wasKeyPressed(VK_ESCAPE)) {
		state = AppState::PAUSE_MENU;
		input->captureMouse(false);
	}
}

void DrawPauseMenu(AppState& state, AppSettings& settings, Input* input) {
	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::Begin("Paused", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);

	ImGui::SetWindowFontScale(1.5f);
	ImGui::Text("Paused");
	ImGui::SetWindowFontScale(1.0f);
	ImGui::Separator();
	ImGui::Spacing();

	if (ImGui::Button("Resume", ImVec2(200, 40))) {
		state = AppState::GAMEPLAY;
		input->captureMouse(true);
	}
	ImGui::Spacing();
	if (ImGui::Button("Help", ImVec2(200, 40))) {
		state = AppState::HELP_SCREEN;
	}
	ImGui::Spacing();
	if (ImGui::Button("Settings", ImVec2(200, 40))) {
		state = AppState::SETTINGS_SCREEN;
	}
	ImGui::Spacing();

	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.3f, 0.4f, 1.0f));
	if (ImGui::Button("Turn on approach mode", ImVec2(200, 40))) {
		settings.isApproachMode = true; // Ћогика включени€
	}
	ImGui::PopStyleColor();

	ImGui::Spacing();
	if (ImGui::Button("Main menu", ImVec2(200, 40))) {
		state = AppState::WELCOME_SCREEN;
	}
	ImGui::Spacing();
	if (ImGui::Button("Exit", ImVec2(200, 40))) {
		PostQuitMessage(0);
	}
	ImGui::End();
}