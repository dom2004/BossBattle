#include "GameOverState.h"
#include "SaveManager.h"
#include "GameStateMachine.h"
#include "PlayingState.h"
#include "TitleState.h"
#include "raylib.h"

void GameOverState::Update(float dt, GameStateMachine& machine) {
	UpdateMusicStream(m_gameOverMusic);

	if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
		m_ctx.ResetNewRun();
		machine.ChangeState(std::make_unique<PlayingState>(m_ctx));
	}
	else if (IsKeyPressed(KEY_ESCAPE)) {
		machine.ChangeState(std::make_unique<TitleState>(m_ctx));
	}
}

void GameOverState::Enter() {
	m_gameOverMusic = LoadMusicStream("Assets/GameOverMusic.mp3");
	m_gameOverMusic.looping = false;
	SetMusicVolume(m_gameOverMusic, 0.5f);
	PlayMusicStream(m_gameOverMusic);

	if (m_ctx.Score > m_ctx.HighScore) {
		m_ctx.HighScore = m_ctx.Score;
	}

	SaveData current = SaveManager::Load();
	current.highScore = std::max(current.highScore, m_ctx.HighScore);
	current.lastScore = m_ctx.Score;
	current.highestLevel = std::max(current.highestLevel, m_ctx.Level);
	SaveManager::Save(current);
}

void GameOverState::Exit() {
	if (m_gameOverMusic.ctxData != nullptr) {
		StopMusicStream(m_gameOverMusic);
		UnloadMusicStream(m_gameOverMusic);
		m_gameOverMusic.ctxData = nullptr;
	}
}

void GameOverState::Draw() {
	int h = GetScreenHeight();
	int w = GetScreenWidth();

	const char* header = "SYSTEM OVERRUN - GAME OVER";
	const char* stats = TextFormat("FINAL SCORE: %06d	|	HIGH SCORE: %06d", m_ctx.Score, m_ctx.HighScore);
	const char* prompt = "PRESS [ENTER] TO PLAY AGAIN	|	[ESC] TITLE";

	DrawText(header, (w - MeasureText(header, 46)) / 2, h / 2, 46, RED);
	DrawText(stats, (w - MeasureText(stats, 26)) / 2, h / 2 - 20, 26, GOLD);
	DrawText(prompt, (w - MeasureText(prompt, 24)) / 2, h / 2 + 50, 24, RAYWHITE);
}