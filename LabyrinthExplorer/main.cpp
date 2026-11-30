#include "raylib.h"

int main() {

	const int screenHeight = 600;
	const int screenWidth = 800;
	InitWindow(screenWidth, screenHeight, "Labyrinth Explorer");
	SetTargetFPS(60);

	Vector2 playerPos = { screenWidth / 2.0f, screenHeight / 2.f };
	float playerSpeed = 250.0f;
	float playerRadius = 18.0f;

	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    playerPos.y -= playerSpeed * dt;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  playerPos.y += playerSpeed * dt;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  playerPos.x -= playerSpeed * dt;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) playerPos.x += playerSpeed * dt;

		BeginDrawing();
		ClearBackground(Color{ 20, 20, 28, 255 });

		DrawText("Test! Move with WASD", 20, 20, 20, WHITE);
		DrawCircleV(playerPos, playerRadius, GOLD);
		EndDrawing();
	}

	CloseWindow();
	return 0;
}