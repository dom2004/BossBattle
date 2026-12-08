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

/// <summary>
/// Initialises constant Player Position.
/// </summary>
struct PlayerTarget : public EngineCore::ITargetable {
	EngineCore::Vec2 Position{ 0.0f, 0.0f };
	EngineCore::Vec2 GetTargetPosition() const override { return Position; }
};

/// <summary>
/// Initialises AI FSM for their states. 
/// </summary>
/// <param name="state"></param>
/// <returns>Specific state from the FSM the case needs</returns>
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

struct GhostSprites {
	int bodyRow;
	int faceCol;
	bool isStunned; 
};

struct GeneratorEffects {
	int col;
	int row;
	bool shuttingDown = false;
	float deathTimer = 0.0f;
	bool finished = false;
};

static GhostSprites GetGhostVisuals(size_t agentIndex, EngineCore::AIStateID state, float timer) {
	static const int hunterColorRows[] = { 0,1,2,3 };
	int baseRow = hunterColorRows[agentIndex % 4];

	if (state == EngineCore::AIStateID::STUN) {
		bool flashWhite = (static_cast<int>(timer * 6.0f) % 2) == 1;
		return { flashWhite ? 9 : 8, -1, true };
	}

	int faceCol = 1;
	switch (state) {
		case EngineCore::AIStateID::PATROL: faceCol = 1; break;
		case EngineCore::AIStateID::INVESTIGATE: faceCol = 7; break;
		case EngineCore::AIStateID::HUNT: faceCol = 0; break;
		case EngineCore::AIStateID::AMBUSH: faceCol = 6; break;
		default: faceCol = 1; break;
	}

	return { baseRow, faceCol, false };
}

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

/// <summary>
/// Main Game loop
/// </summary>
/// <returns>0 for debug purposes</returns>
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
	MaximizeWindow();
	SetTargetFPS(60);

	AssetManager assets;
	assets.LoadTex("tileset", "assets/PacManAssets_Map_TileSet.png");
	assets.LoadTex("ghosts", "assets/PacManAssets-Ghosts.png");
	assets.LoadTex("generator", "assets/EnergyOrb.png");
	assets.LoadTex("generator_death", "assets/EnergyOrbDeath.png");

	rlImGuiSetup(true);
	bool showMenu = false;
	float aiSpeed = 140.0f;
	struct ResPreset { const char* label; int w; int h; };
	const ResPreset resPresets[] = {
		{"1200 x 912 (Native 1:1)", 1200, 912},
		{"1280 x 720 (720p)", 1280, 720},
		{"1600 x 900 (900p)", 1600, 900},
		{"1920 x 1080 (1080p)", 1920, 1080}
	};
	int currentResIndex = 0;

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

	std::vector<GeneratorEffects> genEffects;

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

	auto syncGenerators = [&]() {
		genEffects.clear();
		for (int r = 0; r < map.GetRows(); ++r) {
			for (int c = 0; c < map.GetCols(); ++c) {
				if (map.GetTileType(c, r) == EngineCore::TileType::Generator) {
					genEffects.push_back({ c, r, false, 0.0f, false });
				}
			}
		}
	};
	syncGenerators();

	// Main loop
	while (!WindowShouldClose()) {
		float dt = GetFrameTime();

		float screenW = static_cast<float>(GetScreenWidth());
		float screenH = static_cast<float>(GetScreenHeight());

		float scale = std::min(screenW / virtualWidth, screenH / virtualHeight);

		Camera2D camera = { 0 };
		camera.target = { virtualWidth * 0.5f, virtualHeight * 0.5f };
		camera.offset = { screenW * 0.5f, screenH * 0.5f };
		camera.rotation = 0.0f;
		camera.zoom = scale;

		if (!ImGui::GetIO().WantCaptureKeyboard && IsKeyPressed(KEY_R)) {
			seed++;
			map.GenerateMaze(seed, 14, 4);
			navMesh.BuildFromGrid(map);
			playerPhysics.SetPosition(map.GetPlayerSpawnWorldPos());
			playerPhysics.SetVelocity({ 0.0f, 0.0f });
			spawnAgents();
			syncGenerators();
		}

		if (IsKeyPressed(KEY_TAB)) {
			showMenu = !showMenu;
		}

		if (!ImGui::GetIO().WantCaptureKeyboard && IsKeyPressed(KEY_F11)) {
			ToggleBorderlessWindowed();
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

		const float genDeathFps = 24.0f;
		const int genDeathTotalFrames = 36;
		const float genDeathDuration = genDeathTotalFrames / genDeathFps;

		for (auto& gen : genEffects) {
			if (!gen.shuttingDown && !gen.finished) {
				EngineCore::Vec2 gPos = map.GridToWorldCenter(gen.col, gen.row);
				if ((playerPhysics.GetPosition() - gPos).Length() < tileSize * 0.6f) {
					gen.shuttingDown = true;
					gen.deathTimer = 0.0f;
				}
			}
			else if (gen.shuttingDown && !gen.finished) {
				gen.deathTimer += dt;
				if (gen.deathTimer >= genDeathDuration) {
					gen.finished = true;
				}
			}
		}

		BeginDrawing();
		ClearBackground(Color{ 18,20,26,255 });

		BeginMode2D(camera);

		const float srcTilePx = 16.0f;
		const bool hasTileset = assets.HasTex("tileset");
		
		const bool hasGhosts = assets.HasTex("ghosts");
		const int animFrame = static_cast<int>(GetTime() * 8.0) % 4;
		const float ghostDrawSize = tileSize * 1.15f;

		const bool hasGenerator = assets.HasTex("generator");
		const int genTotalFrames = 80;
		const int genFrame = static_cast<int>(GetTime() * 24.0) % genTotalFrames;
		const int genCol = genFrame % 9;
		const int genRow = genFrame / 9;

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
					auto it = std::find_if(genEffects.begin(), genEffects.end(), [&](const GeneratorEffects& g) {return g.col == c && g.row == r; });
					if (it != genEffects.end() && it->finished) {
						DrawCircle(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.16f, Color{ 25, 35, 56, 255 });
						DrawCircleLines(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.22f, Color{ 45, 70, 95, 255 });
					}
					else if (it != genEffects.end() && it->shuttingDown && assets.HasTex("generator_death")) {
						int frame = std::min(static_cast<int>(it->deathTimer * genDeathFps), genTotalFrames - 1);
						int dCol = frame % 6;
						int dRow = frame / 6;
						assets.DrawTile("generator_death", dCol, dRow, 64.0f, centre, tileSize * 1.4f);
					}
					else if (hasGenerator) {
						assets.DrawTile("generator", genCol, genRow, 64.0f, centre, tileSize * 1.4f);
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

			/*for (const auto& agent : agents) {
				EngineCore::Vec2 aPos = agent.GetPosition();
				EngineCore::Vec2 facing = agent.GetFacingVector();
				EngineCore::Vec2 trailPos = agent.GetTargetPosition();

				DrawCircle(static_cast<int>(aPos.x), static_cast<int>(aPos.y), agent.Radius, RED);
				DrawLine(static_cast<int>(aPos.x), static_cast<int>(aPos.y), static_cast<int>(aPos.x + facing.x * (agent.Radius + 10.0f)), static_cast<int>(aPos.y + facing.y * (agent.Radius + 10.0f)), WHITE);
				DrawCircle(static_cast<int>(trailPos.x), static_cast<int>(trailPos.y), 4.0f, ORANGE);
			}*/

			for (size_t i = 0; i < agents.size(); ++i) {
				const auto& agent = agents[i];
				EngineCore::Vec2 facing = agent.GetFacingVector();
				EngineCore::Vec2 aPos = agent.GetPosition();

				if (hasGhosts) {
					GhostSprites tex = GetGhostVisuals(i, aiControllers[i]->Current, static_cast<float>(GetTime()));
					assets.DrawTile("ghosts", animFrame, tex.bodyRow, 32.0f, aPos, ghostDrawSize);

					if (!tex.isStunned && tex.faceCol >= 0) {
						EngineCore::Vec2 eyePos = { aPos.x + facing.x * 2.5f, aPos.y + facing.y * 2.0f };
						assets.DrawTile("ghosts", tex.faceCol, 20, 16.0f, eyePos, ghostDrawSize);
					}
				}
				else {
					DrawCircle(static_cast<int>(aPos.x), static_cast<int>(aPos.y), agent.Radius, RED);
				}
				if (showPaths) {
					EngineCore::Vec2 trailPos = agent.GetTargetPosition();
					DrawLine(static_cast<int>(aPos.x), static_cast<int>(aPos.y), static_cast<int>(aPos.x + facing.x * (agent.Radius + 10.0f)), static_cast<int>(aPos.y + facing.y * (agent.Radius + 10.0f)), WHITE);
					DrawCircle(static_cast<int>(trailPos.x), static_cast<int>(trailPos.y), 4.0f, ORANGE);
				}
			}

			DrawCircle(static_cast<int>(pPos.x), static_cast<int>(pPos.y), entityRadius, YELLOW);

			EndMode2D();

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
					ImGui::TableSetupColumn("Distance / LOS");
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
				ImGui::SeparatorText("Generators");
				if (ImGui::Button("Trigger Gen Shutdown")) {
					for (auto& gen : genEffects) {
						if (!gen.shuttingDown && !gen.finished) {
							gen.shuttingDown = true;
							gen.deathTimer = 0.0f;
							break;
						}
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Shutdown All Gens")) {
					for (auto& gen : genEffects) {
						if (!gen.shuttingDown && !gen.finished) {
							gen.shuttingDown = true;
							gen.deathTimer = 0.0F;
						}
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Restore All")) {
					for (auto& gen : genEffects) {
						gen.shuttingDown = false;
						gen.deathTimer = 0.0f;
						gen.finished = false;
					}
				}
				ImGui::SeparatorText("Window");
				bool isBorderless = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
				if (ImGui::Checkbox("Borderless Fullscreen [F11]", &isBorderless)) {
					if (IsWindowState(FLAG_WINDOW_MAXIMIZED)) {
						RestoreWindow();
					}
					ToggleBorderlessWindowed();
				}

				if (ImGui::BeginCombo("Resolution", resPresets[currentResIndex].label)) {
					for (int i = 0; i < IM_ARRAYSIZE(resPresets); ++i) {
						bool isSelected = (currentResIndex == i);
						if (ImGui::Selectable(resPresets[i].label, isSelected)) {
							currentResIndex = i;

							if (isBorderless || IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
								ToggleBorderlessWindowed();
								isBorderless = false;
							}
							if (IsWindowState(FLAG_WINDOW_MAXIMIZED)) {
								RestoreWindow();
							}

							SetWindowSize(resPresets[i].w, resPresets[i].h);

							int monitor = GetCurrentMonitor();
							int monW = GetMonitorWidth(monitor);
							int monH = GetMonitorHeight(monitor);
							SetWindowPosition((monW - resPresets[i].w) / 2, (monH - resPresets[i].h) / 2);
						}
						if (isSelected) {
							ImGui::SetItemDefaultFocus();
						}
					}
					ImGui::EndCombo();
				}
				ImGui::TextDisabled("Active: %d x %d", GetScreenWidth(), GetScreenHeight());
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
					syncGenerators();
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