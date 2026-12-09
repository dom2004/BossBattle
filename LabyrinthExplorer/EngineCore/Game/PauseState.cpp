#include "PauseState.h"
#include "GameStateMachine.h"
#include "SettingsState.h"
#include "TitleState.h"
#include "raylib.h"

void PauseState::Update(float dt, GameStateMachine& machine) {
	if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
		machine.PopOverlay();
	}
	else if (IsKeyPressed(KEY_Q)) {
		machine.ChangeState(std::make_unique<TitleState>(m_ctx));
	}
	else if (IsKeyPressed(KEY_S)) {
		machine.PushOverlay(std::make_unique<SettingsState>(m_ctx));
	}
}

void PauseState::Draw() {
	int w = GetScreenWidth();
	int h = GetScreenHeight();
	DrawRectangle(0, 0, w, h, Color{ 10,12,18,185 });

	const char* paused = "PAUSED";
	const char* controls = "[ESC / P] Resume	|	[S] Settings	|	[Q] Quit to Title"; 
	DrawText(paused, (w - MeasureText(paused, 48)) / 2, h / 3, 48, RAYWHITE);
	DrawText(controls, (w - MeasureText(controls, 24)) / 2, h / 2, 24, LIGHTGRAY);
}