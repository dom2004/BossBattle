#pragma once
#include "raylib.h"
#include "EngineCore/Assets/AssetManager.h"

struct GameContext {
	AssetManager* Assets = nullptr;
	Camera2D Camera{ 0 };

	const int Cols = 25;
	const int Rows = 19;
	const float TileSize = 48.0f;
	const float VirtualWidth = 25 * 48.0f;
	const float VirtualHeight = 19 * 48.0f;

	unsigned int Seed = 1;
	int Level = 1;
	int Score = 0;
	int HighScore = 0;
	int Lives = 3;
	bool GodMode = false;
	float BaseAISpeed = 140.0f;
	float PlayerSpeed = 220.0f;
	bool EnableFogOfWar = true;
	float VisionRadius = 150.0f;

	bool ShowDebugMenu = false;
	bool ShowNavMesh = false;
	bool ShowPaths = false;


	void ResetNewRun() {
		Seed = 1;
		Level = 1;
		Score = 0;
		Lives = 3;
		BaseAISpeed = 140.0f;
		EnableFogOfWar = true;
	}
};
