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
#include "EngineCore/AI/AIController.h"
#include "EngineCore/Assets/AssetManager.h"
#include <algorithm>
#include <vector>

struct PlayerTarget : public EngineCore::ITargetable {
	EngineCore::Vec2 Position{ 0.0f, 0.0f };
	EngineCore::Vec2 GetTargetPosition() const override { return Position; }
};

static std::pair<const char*, ImVec4> GetAIStateDisplay(EngineCore::AIStateID state) {
	switch (state) {
	case EngineCore::AIStateID::PATROL:      return { "PATROL",      ImVec4(0.45f, 0.75f, 1.00f, 1.0f) }; 
	case EngineCore::AIStateID::INVESTIGATE: return { "INVESTIGATE", ImVec4(1.00f, 0.80f, 0.25f, 1.0f) }; 
	case EngineCore::AIStateID::HUNT:        return { "HUNT",        ImVec4(1.00f, 0.30f, 0.30f, 1.0f) }; 
	case EngineCore::AIStateID::AMBUSH:      return { "AMBUSH",      ImVec4(0.85f, 0.35f, 1.00f, 1.0f) }; 
	case EngineCore::AIStateID::STUN:        return { "STUN",        ImVec4(0.60f, 0.60f, 0.60f, 1.0f) }; 
	default:                                 return { "UNKNOWN",     ImVec4(1.00f, 1.00f, 1.00f, 1.0f) };
	}
}

struct TileSprite {
	int col;
	int row;
	float rotation;
};

static TileSprite GetPacManWallTile(const EngineCore::GridMap& map, int c, int r) {
	auto isWall = [&](int x, int y) {
		if (x < 0 || x >= map.GetCols() || y < 0 || y >= map.GetRows()) return false;
		return map.GetTileType(x, y) == EngineCore::TileType::Wall;
		};

	int mask = 0;
	if (isWall(c, r - 1)) mask |= 1; 
	if (isWall(c + 1, r)) mask |= 2; 
	if (isWall(c, r + 1)) mask |= 4; 
	if (isWall(c - 1, r)) mask |= 8; 

	switch (mask) {
	case 0:  return { 4, 3,   0.0f }; 
	case 1:  return { 9, 0,   180.0f }; 
	case 2:  return { 9, 0,  270.0f }; 
	case 3:  return { 0, 2,   0.0f }; 
	case 4:  return { 9, 0, 0.0f }; 
	case 5:  return { 14, 9,  0.0f }; 
	case 6:  return { 0, 0,   0.0f };
	case 7:  return { 0, 1,   0.0f }; 
	case 8:  return { 9, 0, 90.0f }; 
	case 9:  return { 2, 2,   0.0f }; 
	case 10: return { 14, 9, 90.0f }; 
	case 11: return { 1, 2,   0.0f }; 
	case 12: return { 2, 0,   0.0f }; 
	case 13: return { 2, 1,   0.0f }; 
	case 14: return { 1, 0,   0.0f }; 
	case 15: return { 1, 1,   0.0f }; 
	default: return { 1, 1,   0.0f };
	}
}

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

	AssetManager assets;
	assets.LoadTex("tileset", "assets/PacManAssets_Map_TileSet.png");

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

	std::vector<std::unique_ptr<EngineCore::AIController>> aiControllers;
	std::vector<EngineCore::Agent> agents;

	auto spawnAgents = [&]() {
		agents.clear();
		aiControllers.clear();

		const auto spawns = map.GetHunterSpawnsWorldPos();
		aiControllers.reserve(spawns.size());
		agents.reserve(spawns.size());

		for (const auto& spawnPos : spawns) {
			auto controller = std::make_unique<EngineCore::AIController>(&navMesh, &map, &playerTarget, &agents);
			EngineCore::Agent agent(spawnPos, 0.0f, &controller->Path, entityRadius);
			agent.MaxSpeed = aiSpeed;
			agent.Steering = 12.0f;
			agent.TrailDistance = tileSize * 0.6f;

			agents.push_back(agent);
			aiControllers.push_back(std::move(controller));

		}
		};

	spawnAgents();

	// Main loop
	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		if (!ImGui::GetIO().WantCaptureKeyboard && IsKeyPressed(KEY_R)) {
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

		EngineCore::Vec2 pPos = playerPhysics.GetPosition();
		EngineCore::Vec2 pVel = playerPhysics.GetVelocity();
		for (size_t i = 0; i < agents.size(); ++i) {
			aiControllers[i]->Update(agents[i], dt);
		}

		for (auto& agent : agents) {
			agent.Update(dt);
			agent.GetPhysics().ResolveWallCollisions(map, agent.Radius);
		}


		BeginDrawing();
		ClearBackground(Color{ 18,20,26,255 });

		const float srcTilePx = 16.0f;
		const bool hasTileset = assets.HasTex("tileset");

		for (int r = 0; r < map.GetRows(); ++r) {
			for (int c = 0; c < map.GetCols(); ++c) {
				EngineCore::TileType tileType = map.GetTileType(c, r);
				EngineCore::Vec2 centre = map.GridToWorldCenter(c, r);
				int px = static_cast<int>(c * tileSize);
				int py = static_cast<int>(r * tileSize);
				int size = static_cast<int>(tileSize);

				DrawRectangle(px, py, size, size, Color{ 12, 14, 20, 255 });

				if (tileType == EngineCore::TileType::Wall) {
					if (hasTileset) {
						TileSprite wTile = GetPacManWallTile(map, c, r);
						assets.DrawTile("tileset", wTile.col, wTile.row, srcTilePx, centre, tileSize, wTile.rotation);
					}
					else {
						DrawRectangle(px, py, size, size, Color{ 50, 50, 50, 255 });
						DrawRectangleLines(px, py, size, size, Color{ 100, 100, 100, 255 });
					}
				}
				else if (tileType == EngineCore::TileType::Generator) {
					if (hasTileset) {
						DrawCircle(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.28f, Color{ 0, 200, 0, 255 });
					}
					else {
						DrawCircle(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.28f, Color{ 0, 200, 0, 255 });
						DrawCircleLines(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.34f, Color{ 0, 255, 0, 255 });
					}
				}
			}
		}

			if (showNavMesh) {
				navMesh.DrawDebug(true);
			}

			if (showPaths) {
				for (size_t i = 0; i < aiControllers.size(); ++i) {
					const auto& _fullpath = aiControllers[i]->Path.CurrentPath;
					if (!_fullpath.empty()) {
						EngineCore::Vec2 aPos = agents[i].GetPosition();
						DrawLine(static_cast<int>(aPos.x), static_cast<int>(aPos.y), static_cast<int>(_fullpath[0].x), static_cast<int>(_fullpath[0].y), YELLOW);

						for (size_t j = 1; j < _fullpath.size(); ++j) {
							DrawLine(static_cast<int>(_fullpath[j - 1].x), static_cast<int>(_fullpath[j - 1].y), static_cast<int>(_fullpath[j].x), static_cast<int>(_fullpath[j].y), YELLOW);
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

			DrawCircle(static_cast<int>(pPos.x), static_cast<int>(pPos.y), entityRadius, YELLOW);

			if (showMenu) {
				rlImGuiBegin();

				ImGui::Begin("Debug Menu [TAB]");
				ImGui::Text("FPS: %d", GetFPS());
				bool aiSpeedChanged = ImGui::SliderFloat("Agent Speed", &aiSpeed, 50.0f, 300.0f);
				bool playerSpeedChanged = ImGui::SliderFloat("Player Speed", &playerSpeed, 50.0f, 300.0f);
				ImGui::Checkbox("Show NavMesh", &showNavMesh);
				ImGui::Checkbox("Show A* Paths", &showPaths);
				if (ImGui::InputScalar("Seed", ImGuiDataType_U32, &seed, nullptr, nullptr, "%u", ImGuiInputTextFlags_EnterReturnsTrue)) {
					seed;
					map.GenerateMaze(seed, 14, 4);
					navMesh.BuildFromGrid(map);
					playerPhysics.SetPosition(map.GetPlayerSpawnWorldPos());
					playerPhysics.SetVelocity({ 0.0f, 0.0f });
					spawnAgents();
				}
				ImGui::SeparatorText("AI Agents");

				if (ImGui::BeginTable("AgentStatesTable", 4, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
					ImGui::TableSetupColumn("Agent", ImGuiTableColumnFlags_WidthFixed, 55.0f);
					ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 95.0f);
					ImGui::TableSetupColumn("Dist / LOS");
					ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 48.0f);
					ImGui::TableHeadersRow();

					for (size_t i = 0; i < aiControllers.size(); ++i) {
						const auto& ai = *aiControllers[i];
						auto [stateName, stateColor] = GetAIStateDisplay(ai.Current);

						ImGui::TableNextRow();
						ImGui::PushID(static_cast<int>(i));

						ImGui::TableSetColumnIndex(0);
						ImGui::Text("Hunter %zu", i + 1);

						ImGui::TableSetColumnIndex(1);
						ImGui::TextColored(stateColor, "%s", stateName);

						ImGui::TableSetColumnIndex(2);
						ImGui::Text("%.0fpx %s", ai.DistanceToPlayer, ai.CanSeePlayer ? "[LOS]" : "");

						ImGui::TableSetColumnIndex(3);
						if (ImGui::SmallButton("Stun")) {
							aiControllers[i]->Stun(2.5f);
						}

						ImGui::PopID();
					}

					ImGui::EndTable();
				}
				if (ImGui::Button("Reset")) {
					aiSpeed = 140.0f;
					aiSpeedChanged = true;
					playerSpeed = 220.0f;
					playerSpeedChanged = true;
					showNavMesh = false;
					showPaths = false;
					seed = 1;
					map.GenerateMaze(seed, 14, 4);
					navMesh.BuildFromGrid(map);
					playerPhysics.SetPosition(map.GetPlayerSpawnWorldPos());
					playerPhysics.SetVelocity({ 0.0f, 0.0f });
					spawnAgents();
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
		assets.UnloadAll();
		rlImGuiShutdown();
		CloseWindow();
		return 0;

	}