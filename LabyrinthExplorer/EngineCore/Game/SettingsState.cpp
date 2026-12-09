#include "SettingsState.h"
#include "GameStateMachine.h"
#include "raylib.h"
#include <algorithm>

void SettingsState::Enter() {
	m_masterVolume = GetMasterVolume();
	m_dragging = false;
}

void SettingsState::Update(float dt, GameStateMachine& machine) {
	int w = GetScreenWidth();
	int h = GetScreenHeight();

	Rectangle bar = { (w - 320) * 0.5f, h * 0.5f - 8.0f, 320.0f, 16.0f };
	Rectangle hitbox = { bar.x - 10.0f, bar.y - 12.0f, bar.width + 20.0f, bar.height + 24.0f };
	Vector2 mouse = GetMousePosition();

	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, hitbox)) {
		m_dragging = true;
	}
	if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
		m_dragging = false;
	}
	if (m_dragging) {
		m_masterVolume = std::clamp((mouse.x - bar.x) / bar.width, 0.0f, 1.0f);
		SetMasterVolume(m_masterVolume);
	}

	if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
		machine.PopOverlay();
	}
}

void SettingsState::Draw() {
	int w = GetScreenWidth();
	int h = GetScreenHeight();

	DrawRectangle(0, 0, w, h, Color{ 10, 12, 18, 220 });

	const char* title = "SETTINGS";
	DrawText(title, (w - MeasureText(title, 48)) / 2, h / 3, 48, RAYWHITE);

	int volPercent = static_cast<int>(m_masterVolume * 100.0f + 0.5f);
	const char* volText = TextFormat("MASTER VOLUME: %d%%", volPercent);
	DrawText(volText, (w - MeasureText(volText, 24)) / 2, (h / 2) - 44, 24, LIGHTGRAY);

	int barW = 320;
	int barH = 16;
	int barX = (w - barW) / 2;
	int barY = (h / 2) - 8;

	DrawRectangle(barX, barY, barW, barH, Color{ 25, 30, 42, 255 });
	DrawRectangle(barX, barY, static_cast<int>(barW * m_masterVolume), barH, Color{ 144, 210, 255, 255 });
	DrawRectangleLines(barX, barY, barW, barH, RAYWHITE);

	const char* controls = "[Drag] Adjust Volume   |   [ESC] Back";
	DrawText(controls, (w - MeasureText(controls, 20)) / 2, static_cast<int>(h * 0.65f), 20, LIGHTGRAY);
}