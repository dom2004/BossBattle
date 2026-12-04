#include "raylib.h"
#include "EngineCore/Shapes/AABB.h"
#include "EngineCore/Shapes/Circle.h"
#include "EngineCore/Math/Vec2.h"	
#include "EngineCore/GridMap.h"

int main() {

	// Set up window 
	SetConfigFlags(FLAG_BORDERLESS_WINDOWED_MODE);
	InitWindow(0, 0, "Labyrinth Explorer - Procedural Maze");
	SetTargetFPS(60);

	const int cols = 25;
	const int rows = 19;
	const float tileSize = 48.0f;

	float screenW = static_cast<float>(GetScreenWidth());
	float screenH = static_cast<float>(GetScreenHeight());

	EngineCore::GridMap map(cols, rows, tileSize);
	unsigned int seed = 1;
	map.GenerateMaze(seed, 14, 4);

	EngineCore::Circle playerCircle(map.GetPlayerSpawnWorldPos(), tileSize * 0.35);
	float playerSpeed = 250.0f;


	// Main loop
	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		if (IsKeyPressed(KEY_R)) {
			seed++;
			map.GenerateMaze(seed, 14, 4);
			playerCircle._position = map.GetPlayerSpawnWorldPos();
		}

		EngineCore::Vec2 input = { 0.0f, 0.0f };
		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    input.y -= 1.0f;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  input.y += 1.0f;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  input.x -= 1.0f;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

		playerCircle._position += input.Normalised() * playerSpeed * dt;


		BeginDrawing();
		ClearBackground(Color {18,20,26,255});

		for (int r = 0; r < map.GetRows(); ++r) {
			for (int c = 0; c < map.GetCols(); ++c) {
				EngineCore::TileType tileType = map.GetTileType(c, r);
				int px = static_cast<int>(c * tileSize);
				int py = static_cast<int>(r * tileSize);
				int size = static_cast<int>(tileSize);

				if (tileType == EngineCore::TileType::Wall) {
					DrawRectangle(px, py, size, size, Color{ 50, 50, 50, 255 });
					DrawRectangleLines(px, py, size, size, Color{ 100, 100, 100, 255 });
				}
				else {
					DrawRectangle(px, py, size, size, Color{ 30, 30, 30, 255 });

					if (tileType == EngineCore::TileType::Generator) {
						EngineCore::Vec2 center = map.GridToWorldCenter(c, r);
						DrawCircle(static_cast<int>(center.x), static_cast<int>(center.y), tileSize * 0.28f, Color{ 0, 200, 0, 255 });
						DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), tileSize * 0.34f, Color{ 0, 255, 0, 255 });
					}
				}
		
			}
		}

		for (const auto& spawn : map.GetHunterSpawnsWorldPos()) {
			DrawCircle(static_cast<int>(spawn.x), static_cast<int>(spawn.y), tileSize * 0.35f, Color{ 200, 0, 0, 255 });
		}

		DrawCircle(static_cast<int>(playerCircle._position.x), static_cast<int>(playerCircle._position.y), playerCircle._radius, Color{ 255, 255, 0, 255 });

		DrawText(TextFormat("Seed: %u | Press [R] to Regenerate Maze with new seed", seed), 20, 20, 20, WHITE);
		EndDrawing();

	}

	CloseWindow();
	return 0;
}