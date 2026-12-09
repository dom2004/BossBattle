#include "TitleState.h"
#include "GameStateMachine.h"
#include "PlayingState.h"
#include "raylib.h"

void TitleState::Update(float dt, GameStateMachine& machine) {
	if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
		m_ctx.ResetNewRun();
		machine.ChangeState(std::make_unique<PlayingState>(m_ctx));
	}
}

void TitleState::Draw() {
	int w = GetScreenWidth();
	int h = GetScreenHeight();

	const char* title = "LABYRINTH EXPLORER";
	const char* subtitle = "Shut down all energy cores. Avoid the hunters!";
	const char* prompt = "PRESS [ENTER] OR [SPACE] TO START";

	ClearBackground(Color{ 14,18,28,230 });

	DrawText(title, (w - MeasureText(title, 52)) / 2, h / 3, 52, GOLD);
	DrawText(subtitle, (w - MeasureText(subtitle, 22)) / 2, h / 3 + 70, 22, RAYWHITE);

	if ((static_cast<int>(GetTime() * 2.5) % 2) == 0) {
		DrawText(prompt, (w - MeasureText(prompt, 26)) / 2, h / 2 + 60, 26, SKYBLUE);
	}
}