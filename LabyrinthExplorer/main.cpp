#include "raylib.h"
#include "imgui.h"
#include "rlimgui.h"
#include "EngineCore/Shapes/AABB.h"
#include "EngineCore/Shapes/Circle.h"
#include "EngineCore/Math/Vec2.h"	
#include "EngineCore/World/GridMap.h"
#include "EngineCore/AI/Agent.h"
#include "EngineCore/AI/PhysicsObject.h"
#include "EngineCore/AI/NavMesh.h"
#include "EngineCore/AI/PathFollowBehaviour.h"
#include <algorithm>
#include <vector>

struct PlayerTarget : public EngineCore::ITargetable {
	EngineCore::Vec2 Position{ 0.0f, 0.0f };
	EngineCore::Vec2 GetTargetPosition() const override { return Position; }
};

class SeekBehaviour : public EngineCore::SteeringBehaviour {
public: 
	const EngineCore::ITargetable* Target = nullptr;

	explicit SeekBehaviour(const EngineCore::ITargetable* target) : Target(target) {}

	EngineCore::Vec2 CalculateSteeringForce(const EngineCore::Agent& agent) override {
		if (!Target) return { 0.0f, 0.0f };

		EngineCore::Vec2 toTarget = Target->GetTargetPosition() - agent.GetPosition();
		if (toTarget.LengthSq() < 0.0001f) return { 0.0f, 0.0f };

		EngineCore::Vec2 desiredVelocity = toTarget.Normalised() * agent.MaxSpeed;
		return desiredVelocity - agent.GetVelocity();
	}
};

int main() {
	// Maze Variables
	const int cols = 25;
	const int rows = 19;
	const float tileSize = 48.0f;

	// Set up window 
	const float virtualWidth = cols * tileSize;
	const float virtualHeight = rows * tileSize;
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(static_cast<int>(virtualWidth), static_cast<int>(virtualHeight), "Labyrinth Explorer - Agent and Physics Test");
	SetTargetFPS(60);

	rlImGuiSetup(true);
	bool showMenu = true;
	float aiSpeed = 140.0f;

	EngineCore::GridMap map(cols, rows, tileSize);
	unsigned int seed = 1;
	map.GenerateMaze(seed, 14, 4);

	const float entityRadius = tileSize * 0.35f;
	EngineCore::PhysicsObject playerPhysics(1.0f, map.GetPlayerSpawnWorldPos());
	PlayerTarget playerTarget;
	playerTarget.Position = playerPhysics.GetPosition();
	float playerSpeed = 220.0f;

	EngineCore::NavMesh navMesh;
	navMesh.BuildFromGrid(map);

	bool showNavMesh = false;
	bool showPaths = false;

	std::vector<EngineCore::PathFollowBehaviour> pathBehaviours;
	SeekBehaviour seekPlayer(&playerTarget);
	std::vector<EngineCore::Agent> agents;

	auto spawnAgents = [&]() {
		agents.clear();
		pathBehaviours.clear();
		
		const auto spawns = map.GetHunterSpawnsWorldPos();
		pathBehaviours.reserve(spawns.size());
		agents.reserve(spawns.size());

		for (const auto& spawnPos : spawns) {
			pathBehaviours.emplace_back(&navMesh, &playerTarget, tileSize * 0.3f);
			EngineCore::Agent agent(spawnPos, 0.0f, &pathBehaviours.back(), entityRadius);
			agent.MaxSpeed = aiSpeed;
			agent.Steering = 8.0f;
			agent.TrailDistance = 24.0f;
			agents.push_back(agent);
		}
	};

	spawnAgents();

	// Main loop
	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		if (IsKeyPressed(KEY_R)) {
			seed++;
			map.GenerateMaze(seed, 14, 4);
			navMesh.BuildFromGrid(map);
			playerPhysics.SetPosition(map.GetPlayerSpawnWorldPos());
			playerPhysics.SetVelocity({ 0.0f, 0.0f });
			spawnAgents();
		}

		if (IsKeyPressed(KEY_TAB)) {
			showMenu = !showMenu;
		}

		EngineCore::Vec2 input = { 0.0f, 0.0f };
		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    input.y -= 1.0f;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  input.y += 1.0f;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  input.x -= 1.0f;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

		playerPhysics.SetVelocity(input.Normalised() * playerSpeed);
		playerPhysics.Update(dt);
		playerPhysics.ResolveWallCollisions(map, entityRadius);
		playerTarget.Position = playerPhysics.GetPosition();

		for (auto& agent : agents) {
			agent.Update(dt);
			agent.GetPhysics();
			agent.GetPhysics().ResolveWallCollisions(map, agent.Radius);
		}


		BeginDrawing();
		ClearBackground(Color{ 18,20,26,255 });

		for (int r = 0; r < map.GetRows(); ++r) {
			for (int c = 0; c < map.GetCols(); ++c) {
				EngineCore::TileType tileType = map.GetTileType(c, r);
				int px = static_cast<int>(c * tileSize);
				int py = static_cast<int>(r * tileSize);
				int size = static_cast<int>(tileSize);

				if (showNavMesh) {
					navMesh.DrawDebug(true);
				}

				if (showPaths) {
					for (const auto& behaviour : pathBehaviours) {
						for (size_t i = 1; i < behaviour.CurrentPath.size(); ++i) {
							DrawLine(static_cast<int>(behaviour.CurrentPath[i - 1].x), static_cast<int>(behaviour.CurrentPath[i - 1].y), static_cast<int>(behaviour.CurrentPath[i].x), static_cast<int>(behaviour.CurrentPath[i].y), YELLOW);
						}
					}
				}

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

		for (const auto& agent : agents) {
			EngineCore::Vec2 aPos = agent.GetPosition();
			EngineCore::Vec2 facing = agent.GetFacingVector();
			EngineCore::Vec2 trailPos = agent.GetTargetPosition();

			DrawCircle(static_cast<int>(aPos.x), static_cast<int>(aPos.y), agent.Radius, RED);
			DrawLine(static_cast<int>(aPos.x), static_cast<int>(aPos.y), static_cast<int>(aPos.x + facing.x * (agent.Radius + 10.0f)), static_cast<int>(aPos.y + facing.y * (agent.Radius + 10.0f)), WHITE);
			DrawCircle(static_cast<int>(trailPos.x), static_cast<int>(trailPos.y), 4.0f, ORANGE);
		}


		EngineCore::Vec2 pPos = playerPhysics.GetPosition();
		DrawCircle(static_cast<int>(pPos.x), static_cast<int>(pPos.y), entityRadius, YELLOW);

		if (showMenu) {
			rlImGuiBegin();

			ImGui::Begin("Debug Menu [TAB]");
			ImGui::Text("FPS: %d", GetFPS());
			bool aiSpeedChanged = ImGui::SliderFloat("Agent Speed", &aiSpeed, 50.0f, 300.0f);
			bool playerSpeedChanged = ImGui::SliderFloat("Player Speed", &playerSpeed, 50.0f, 300.0f);
			ImGui::Checkbox("Show NavMesh", &showNavMesh);
			ImGui::Checkbox("Show A* Paths", &showPaths);
			if (ImGui::Button("Reset")) {
				aiSpeed = 140.0f;
				aiSpeedChanged = true;
				playerSpeed = 220.0f;
				playerSpeedChanged = true;
				showNavMesh = false;
				showPaths = false;
			}

			if (aiSpeedChanged) {
				for (auto& agent : agents) {
					agent.MaxSpeed = aiSpeed;
				}
			}
			ImGui::End();

			rlImGuiEnd();
		}

		DrawText(TextFormat("Seed: %u | Press [R] to Regenerate Maze with a new seed", seed), 14, 14, 20, RAYWHITE);
		EndDrawing();
	}
	rlImGuiShutdown();
	CloseWindow();
	return 0;
}