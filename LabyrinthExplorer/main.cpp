#include "raylib.h"
#include "EngineCore/Shapes/AABB.h"
#include "EngineCore/Shapes/Circle.h"
#include "EngineCore/Math/Vec2.h"	

int main() {

	SetConfigFlags(FLAG_BORDERLESS_WINDOWED_MODE);
	InitWindow(0, 0, "Labyrinth Explorer - Shape Test");
	SetTargetFPS(60);

	float screenW = static_cast<float>(GetScreenWidth());
	float screenH = static_cast<float>(GetScreenHeight());

	Texture2D texture = LoadTexture("Assets/placeholder.png");

	Vector2 playerPos = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.f };
	float playerSpeed = 250.0f;
	float playerRadius = 18.0f;

	float scale = 0.50f; 

	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    playerPos.y -= playerSpeed * dt;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  playerPos.y += playerSpeed * dt;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  playerPos.x -= playerSpeed * dt;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) playerPos.x += playerSpeed * dt;

		BeginDrawing();
		ClearBackground(BLACK);

		DrawText("Test! Move with WASD", 20, 20, 20, WHITE);
		Vector2 drawPos = { playerPos.x - (texture.width * scale) / 2.0f, playerPos.y - (texture.height * scale) / 2.0f };
		DrawTextureEx(texture, drawPos, 0.0f, scale, WHITE);
		EndDrawing();
	}

	UnloadTexture(texture);
	CloseWindow();
	return 0;
}