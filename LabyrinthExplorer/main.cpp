#include "raylib.h"
#include "rlimgui.h"
#include "EngineCore/Assets/AssetManager.h"
#include "EngineCore/Game/GameContext.h"
#include "EngineCore/Game/GameStateMachine.h"
#include "EngineCore/Game/TitleState.h"
#include "EngineCore/Game/SaveManager.h"
#include <algorithm>

int main() {
	GameContext context;
	SaveData save = SaveManager::Load();
	context.HighScore = save.highScore;
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(static_cast<int>(context.VirtualWidth), static_cast<int>(context.VirtualHeight), "Labyrinth Explorer");
	InitAudioDevice();
	SetExitKey(KEY_NULL);	
	MaximizeWindow();
	SetTargetFPS(60);

	AssetManager assets;
	assets.LoadTex("tileset", "assets/PacManAssets_Map_TileSet.png");
	assets.LoadTex("ghosts", "assets/PacManAssets-Ghosts.png");
	assets.LoadTex("generator", "assets/EnergyOrb.png");
	assets.LoadTex("generator_death", "assets/EnergyOrbDeath.png");
	context.Assets = &assets;

	rlImGuiSetup(true);

	GameStateMachine machine;
	machine.ChangeState(std::make_unique<TitleState>(context));

	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		float screenW = static_cast<float>(GetScreenWidth());
		float screenH = static_cast<float>(GetScreenHeight());
		context.Camera.target = { context.VirtualWidth * 0.5f, context.VirtualHeight * 0.5f };
		context.Camera.offset = { screenW * 0.5f, screenH * 0.5f };
		context.Camera.zoom = std::min(screenW / context.VirtualWidth, screenH / context.VirtualHeight);

		if (IsKeyPressed(KEY_F11)) {
			ToggleBorderlessWindowed();
		}

		machine.Update(dt);

		BeginDrawing();
		ClearBackground(Color{ 0,0,0,0 });
		machine.Draw();
		EndDrawing();
	}

	assets.UnloadAll();
	rlImGuiShutdown();
	CloseAudioDevice();
	CloseWindow();
	return 0;
}