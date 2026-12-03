#include "raylib.h"
#include "EngineCore/Shapes/AABB.h"
#include "EngineCore/Shapes/Circle.h"
#include "EngineCore/Math/Vec2.h"	

int main() {

	// Set up window 
	SetConfigFlags(FLAG_BORDERLESS_WINDOWED_MODE);
	InitWindow(0, 0, "Labyrinth Explorer - Shape Test");
	SetTargetFPS(60);

	float screenW = static_cast<float>(GetScreenWidth());
	float screenH = static_cast<float>(GetScreenHeight());

	// Set up shapes
	EngineCore::Circle playerCircle({ screenW * 0.35f, screenH * 0.5f }, 24.0f);
	EngineCore::Circle testCircle({ screenW * 0.65f, screenH * 0.35f }, 40.0f);
	EngineCore::AABB testWall({ screenW * 0.5f, screenH * 0.5f }, 160.0f, 160.0f);

	EngineCore::Shape* playerShape = &playerCircle;
	EngineCore::Shape* wallShape = &testWall;
	EngineCore::Shape* orbShape = &testCircle;

	float playerSpeed = 250.0f;

	// Main loop
	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		EngineCore::Vec2 input = { 0.0f, 0.0f };
		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    input.y -= 1.0f;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  input.y += 1.0f;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  input.x -= 1.0f;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

		playerCircle._position += input.Normalised() * playerSpeed * dt;

		bool hitWall = playerShape->Intersects(*wallShape);
		bool hitOrb = playerShape->Intersects(*orbShape);

		BeginDrawing();
		ClearBackground(BLACK);

		DrawText("WASD / Arrows: Move Circle | Shapes turn RED on Collision", 20, 20, 20, WHITE);

		EngineCore::Vec2 boxMin = testWall.GetMin();
		EngineCore::Vec2 boxSize = testWall.GetSize();
		DrawRectangleLinesEx({boxMin.x, boxMin.y, boxSize.x, boxSize.y}, 3.0f, hitWall ? RED : WHITE);

		DrawCircleLines(static_cast<int>(playerCircle._position.x), static_cast<int>(playerCircle._position.y), playerCircle._radius, hitWall ? RED : YELLOW);

		DrawCircleV({ testCircle._position.x, testCircle._position.y }, testCircle._radius, hitOrb ? RED : GREEN);
		EndDrawing();
	}

	CloseWindow();
	return 0;
}