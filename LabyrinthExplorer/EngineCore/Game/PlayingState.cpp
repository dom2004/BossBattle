#include "PlayingState.h"
#include "GameStateMachine.h"
#include "PauseState.h"
#include "GameOverState.h"
#include "imgui.h"
#include "rlimgui.h"
#include <algorithm>
#include <random>

namespace {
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

	std::pair<const char*, ImVec4> GetAIStateDisplay(EngineCore::AIStateID state) {
		switch (state) {
		case EngineCore::AIStateID::PATROL:      return { "PATROL",      ImVec4(0.45f, 0.85f, 0.45f, 1.0f) };
		case EngineCore::AIStateID::INVESTIGATE: return { "INVESTIGATE", ImVec4(0.95f, 0.80f, 0.25f, 1.0f) };
		case EngineCore::AIStateID::HUNT:        return { "HUNT",        ImVec4(0.95f, 0.30f, 0.30f, 1.0f) };
		case EngineCore::AIStateID::AMBUSH:      return { "AMBUSH",      ImVec4(0.85f, 0.40f, 0.95f, 1.0f) };
		case EngineCore::AIStateID::STUN:        return { "STUNNED",     ImVec4(0.35f, 0.75f, 1.00f, 1.0f) };
		default:                                 return { "UNKNOWN",     ImVec4(0.70f, 0.70f, 0.70f, 1.0f) };
		}
	}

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
}

	PlayingState::PlayingState(GameContext& ctx)
		: m_ctx(ctx),
		m_map(ctx.Cols, ctx.Rows, ctx.TileSize),
		m_playerPhysics(1.0f, { 0.0f, 0.0f }) {}


	void PlayingState::ResetLevel() {
		m_map.GenerateMaze(m_ctx.Seed, 14, 4);
		m_navMesh.BuildFromGrid(m_map);

		m_playerPhysics.SetPosition(m_map.GetPlayerSpawnWorldPos());
		m_playerPhysics.SetVelocity({ 0.0f, 0.0f });
		m_playerTarget.Position = m_playerPhysics.GetPosition();

		EngineCore::Vec2 startPos = m_playerPhysics.GetPosition();
		m_camera.target = { startPos.x, startPos.y };
		m_camera.offset = { GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };
		m_camera.rotation = 0.0f;
		m_camera.zoom = 1.85;

		m_invulnTimer = 1.5;
		m_levelCleared = false;
		m_levelClearTimer = 0.0f;
		SpawnAgents();
		SyncGenerators();
		m_empWaves.clear();
		m_fogRevealTimer = 0.0f;
	}

	void PlayingState::SpawnAgents() {
		m_agents.clear();
		m_aiControllers.clear();

		const float entityRadius = m_ctx.TileSize * 0.35f;
		const int level = std::max(0, m_ctx.Level - 1);

		const float VisionRange = std::min(320.0f + level * 35.0f, 650.0f);
		const float LoseSightTime = std::min(2.0f + level * 35.0f, 5.5f);
		const float AmbushLookAhead = std::min(1.2f + level * 0.25f, 2.8f);
		const float AmbushEnterDistance = std::min(140.0f, 240.0f - level * 0.15f);
		const float AmbushExitDistance = std::min(85.0f, 150.0f - level * 0.10f);
		const float PatrolSpeedScale = std::min(0.60f + level * 0.04f, 0.90f);
		const float RepathInterval = std::min(0.10f, 0.35f - level * 0.04f);
		const float SteeringForce = std::min(12.0f + level * 1.2f, 24.0f);


		const auto spawns = m_map.GetHunterSpawnsWorldPos();
		m_aiControllers.reserve(spawns.size());
		m_agents.reserve(spawns.size());

		for (size_t index = 0; index < spawns.size(); ++index) {
			auto controller = std::make_unique<EngineCore::AIController>(&m_navMesh, &m_map, &m_playerTarget, &m_agents);
			controller->VisionRange = VisionRange;
			controller->LoseSightTime = LoseSightTime;
			controller->AmbushLookAheadMax = AmbushLookAhead;
			controller->AmbushEnterDistance = AmbushEnterDistance;
			controller->AmbushExitDistance = AmbushExitDistance;
			controller->PatrolSpeedScale = PatrolSpeedScale;
			controller->RepathInterval = RepathInterval;

			if (m_ctx.Level >= 2 && index % 2 == 1) {
				controller->AmbushLookAheadMax = std::min(AmbushLookAhead + 0.6f, 3.2f);
				controller->AmbushEnterDistance *= 0.8f;
			}

			EngineCore::Agent agent(spawns[index], 0.0f, &controller->Path, entityRadius);
			agent.MaxSpeed = m_ctx.BaseAISpeed;
			agent.Steering = SteeringForce;
			agent.TrailDistance = m_ctx.TileSize * 0.6f;

			m_agents.push_back(agent);
			m_aiControllers.push_back(std::move(controller));
		}
	}

	void PlayingState::SyncGenerators() {
		m_genEffects.clear();
		for (int r = 0; r < m_map.GetRows(); ++r) {
			for (int c = 0; c < m_map.GetCols(); ++c) {
				if (m_map.GetTileType(c, r) == EngineCore::TileType::Generator) {
					m_genEffects.push_back({ c, r, false, 0.0f, false });
				}
			}
		}
	}

	void PlayingState::Enter() {
		m_fogMask = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
		ResetLevel();
		m_sfxGenShutdown = LoadSound("Assets/Shutdown.wav");
		m_sfxEMPBlast = LoadSound("Assets/Boom.wav");
		m_sfxPlayerDamage = LoadSound("Assets/Hit1.wav");

		m_gameMusic = LoadMusicStream("Assets/MainGameMusic.mp3");
		m_gameMusic.looping = true;
		SetMusicVolume(m_gameMusic, 0.5f);
		PlayMusicStream(m_gameMusic);
	}

	void PlayingState::Exit() {
		UnloadSound(m_sfxGenShutdown);
		UnloadSound(m_sfxEMPBlast);
		UnloadSound(m_sfxPlayerDamage);

		if (m_gameMusic.ctxData != nullptr) {
			StopMusicStream(m_gameMusic);
			UnloadMusicStream(m_gameMusic);
			m_gameMusic.ctxData = nullptr;
		}

		if (m_fogMask.id > 0) {
			UnloadRenderTexture(m_fogMask);
			m_fogMask.id = 0;
		}
	}

	void PlayingState::Update(float dt, GameStateMachine& machine) {
		UpdateMusicStream(m_gameMusic);

		if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
			machine.PushOverlay(std::make_unique<PauseState>(m_ctx));
			return;
		}

		if (IsKeyPressed(KEY_TAB)) {
			m_ctx.ShowDebugMenu = !m_ctx.ShowDebugMenu;
		}

		if (m_levelCleared) {
			m_levelClearTimer -= dt;
			if (m_levelClearTimer <= 0.0f) {
				m_ctx.Level++;
				m_ctx.Seed++;
				m_ctx.BaseAISpeed = std::min(m_ctx.BaseAISpeed + 12.0f, 260.0f);
				ResetLevel();
			}
			return;
		}

		if (m_invulnTimer > 0.0f) m_invulnTimer -= dt;
		if (m_fogRevealTimer > 0.0f) m_fogRevealTimer -= dt;

		EngineCore::Vec2 input = { 0.0f, 0.0f };
		if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    input.y -= 1.0f;
		if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  input.y += 1.0f;
		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  input.x -= 1.0f;
		if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

		if (m_dashCooldown > 0.0f) m_dashCooldown = std::max(0.0f, m_dashCooldown - dt);
		if (m_dashTimer > 0.0f) m_dashTimer = std::max(0.0f, m_dashTimer - dt);

		EngineCore::Vec2 moveDir = input.Normalised();
		if (moveDir.Length() > 0.0f) {
			m_lastMoveDir = moveDir;
		}

		if (IsKeyPressed(KEY_SPACE) && m_dashCooldown <= 0.0f && m_dashTimer <= 0.0f) {
			m_dashTimer = m_dashDuration;
			m_dashCooldown = m_dashMaxCooldown;
		}

		const float entityRadius = m_ctx.TileSize * 0.35;
		if (m_dashTimer > 0.0f) {
			m_playerPhysics.SetVelocity(m_lastMoveDir * (m_ctx.PlayerSpeed * m_dashSpeedMultiplier));
		}
		else {
			m_playerPhysics.SetVelocity(moveDir * m_ctx.PlayerSpeed);
		}

		m_playerPhysics.Update(dt);
		m_playerPhysics.ResolveWallCollisions(m_map, entityRadius);
		m_playerTarget.Position = m_playerPhysics.GetPosition();
		EngineCore::Vec2 pPos = m_playerPhysics.GetPosition();
		float lerpFactor = std::min(1.0f, 10.0f * dt);
		m_camera.target.x += (pPos.x - m_camera.target.x) * lerpFactor;
		m_camera.target.y += (pPos.y - m_camera.target.y) * lerpFactor;

		float halfViewW = (GetScreenWidth() * 0.5f) / m_camera.zoom;
		float halfViewH = (GetScreenHeight() * 0.5f) / m_camera.zoom;
		float mapW = m_map.GetCols() * m_ctx.TileSize;
		float mapH = m_map.GetRows() * m_ctx.TileSize;

		if (mapW > halfViewW * 2.0f) {
			m_camera.target.x = std::clamp(m_camera.target.x, halfViewW, mapW - halfViewW);
		}
		if (mapH > halfViewH * 2.0f) {
			m_camera.target.y = std::clamp(m_camera.target.y, halfViewH, mapH - halfViewH);
		}

		const float genDeathDuration = 36.0f / 24.0f;
		int remainingGens = 0;
		bool anyShuttingDown = false;

		for (auto& gen : m_genEffects) {
			if (!gen.shuttingDown && !gen.finished) {
				EngineCore::Vec2 gPos = m_map.GridToWorldCenter(gen.col, gen.row);
				if ((m_playerPhysics.GetPosition() - gPos).Length() < m_ctx.TileSize * 0.6f) {
					gen.shuttingDown = true;
					gen.deathTimer = 0.0f;
					anyShuttingDown = true;
					m_ctx.Score += 250;
					if (m_ctx.Score > m_ctx.HighScore) m_ctx.HighScore = m_ctx.Score;
				}
			}
			else if (gen.shuttingDown && !gen.finished) {
				anyShuttingDown = true;
				gen.deathTimer += dt;
				if (gen.deathTimer >= genDeathDuration) {
					EngineCore::Vec2 gPos = m_map.GridToWorldCenter(gen.col, gen.row);
					const float empRadius = m_ctx.TileSize * 4.5f;
					for (size_t i = 0; i < m_agents.size(); i++) {
						if ((m_agents[i].GetPosition() - gPos).Length() <= empRadius) {
							m_aiControllers[i]->Stun(3.0f);
						}
					}
					m_empWaves.push_back({ gPos, m_ctx.TileSize * 0.5f, m_ctx.VirtualWidth * 0.65f, 1.0f });
					PlaySound(m_sfxEMPBlast);
					m_fogRevealDuration = 0.4f;
					m_fogRevealTimer = m_fogRevealDuration;
					gen.finished = true;
				}
			}

			if (!gen.finished) {
				remainingGens++;
			}
		}

		if (anyShuttingDown) {
			if (!IsSoundPlaying(m_sfxGenShutdown)) {
				PlaySound(m_sfxGenShutdown);
			}
		}
		else if (IsSoundPlaying(m_sfxGenShutdown)) {
			StopSound(m_sfxGenShutdown);
		}

		for (auto it = m_empWaves.begin(); it != m_empWaves.end();) {
			it->radius += 650.0f * dt;
			it->alpha = 1.0f - (it->radius / it->maxRadius);
			if (it->alpha <= 0.0f) {
				it = m_empWaves.erase(it);
			}
			else {
				++it;
			}
		}

		if (remainingGens == 0 && !m_genEffects.empty() && m_empWaves.empty()) {
			m_levelCleared = true;
			m_levelClearTimer = 2.0f;
			m_ctx.Score += 1000 * m_ctx.Level;
			if (m_ctx.Score > m_ctx.HighScore) m_ctx.HighScore = m_ctx.Score;
			for (auto& ai : m_aiControllers) ai->Stun(2.5f);
			return;
		}

		for (size_t i = 0; i < m_agents.size(); ++i) {
			m_aiControllers[i]->Update(m_agents[i], dt);
			m_agents[i].Update(dt);
			m_agents[i].GetPhysics().ResolveWallCollisions(m_map, m_agents[i].Radius);

			float hitDist = entityRadius + m_agents[i].Radius * 0.85f;
			if ((m_playerPhysics.GetPosition() - m_agents[i].GetPosition()).Length() < hitDist) {
				if (!m_ctx.GodMode && m_aiControllers[i]->Current != EngineCore::AIStateID::STUN && m_invulnTimer <= 0.0f && m_dashTimer <= 0.0f) {
					m_ctx.Lives--;
					PlaySound(m_sfxPlayerDamage);
					if (m_ctx.Lives <= 0) {
						machine.ChangeState(std::make_unique<GameOverState>(m_ctx));
						return;
					}
					m_invulnTimer = 2.0f;
					m_playerPhysics.SetPosition(m_map.GetPlayerSpawnWorldPos());
					m_playerPhysics.SetVelocity({ 0.0f, 0.0f });

					for (auto& controller : m_aiControllers) {
						controller->HasLastKnown = false;
						if (controller->Current == EngineCore::AIStateID::HUNT ||
							controller->Current == EngineCore::AIStateID::INVESTIGATE ||
							controller->Current == EngineCore::AIStateID::AMBUSH) {
							controller->ChangeState(EngineCore::AIStateID::PATROL);
						}
					}
				}
			}
		}
	}

	void PlayingState::Draw() {
		DrawWorld();
		DrawHUD();
		if (m_ctx.ShowDebugMenu) {
			DrawDebugImGui();
		}
	}

	void PlayingState::DrawWorld() {
		AssetManager& assets = *m_ctx.Assets;
		const float tileSize = m_ctx.TileSize;
		const bool hasTileset = assets.HasTex("tileset");
		const bool hasGhosts = assets.HasTex("ghosts");
		const bool hasGenerator = assets.HasTex("generator");

		const int animFrame = static_cast<int>(GetTime() * 8.0) % 4;
		const float ghostDrawSize = tileSize * 1.15f;
		const int genFrame = static_cast<int>(GetTime() * 24.0) % 80;

		BeginMode2D(m_camera);

		for (int r = 0; r < m_map.GetRows(); ++r) {
			for (int c = 0; c < m_map.GetCols(); ++c) {
				EngineCore::TileType tileType = m_map.GetTileType(c, r);
				EngineCore::Vec2 centre = m_map.GridToWorldCenter(c, r);
				int px = static_cast<int>(c * tileSize);
				int py = static_cast<int>(r * tileSize);
				int size = static_cast<int>(tileSize);

				DrawRectangle(px, py, size, size, Color{ 12, 14, 20, 255 });

				if (tileType == EngineCore::TileType::Wall) {
					if (hasTileset) {
						TileSprite wTile = GetPacManWallTile(m_map, c, r);
						assets.DrawTile("tileset", wTile.col, wTile.row, 16.0f, centre, tileSize, wTile.rotation);
					}
					else {
						DrawRectangle(px, py, size, size, Color{ 50, 50, 50, 255 });
					}
				}
				else if (tileType == EngineCore::TileType::Generator) {
					auto it = std::find_if(m_genEffects.begin(), m_genEffects.end(),
						[&](const GeneratorEffects& g) { return g.col == c && g.row == r; });

					if (it != m_genEffects.end() && it->finished) {
						DrawCircle(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.16f, Color{ 25, 35, 50, 255 });
					}
					else if (it != m_genEffects.end() && it->shuttingDown && assets.HasTex("generator_death")) {
						int frame = std::min(static_cast<int>(it->deathTimer * 24.0f), 35);
						assets.DrawTile("generator_death", frame % 6, frame / 6, 64.0f, centre, tileSize * 1.4f);
					}
					else if (hasGenerator) {
						assets.DrawTile("generator", genFrame % 9, genFrame / 9, 64.0f, centre, tileSize * 1.4f);
					}
					else {
						DrawCircle(static_cast<int>(centre.x), static_cast<int>(centre.y), tileSize * 0.28f, GREEN);
					}
				}
			}
		}

		if (m_ctx.ShowNavMesh) m_navMesh.DrawDebug(true);

		for (size_t i = 0; i < m_agents.size(); ++i) {
			EngineCore::Vec2 aPos = m_agents[i].GetPosition();
			EngineCore::Vec2 facing = m_agents[i].GetFacingVector();

			if (hasGhosts) {
				GhostSprites tex = GetGhostVisuals(i, m_aiControllers[i]->Current, static_cast<float>(GetTime()));
				assets.DrawTile("ghosts", animFrame, tex.bodyRow, 32.0f, aPos, ghostDrawSize);
				if (!tex.isStunned && tex.faceCol >= 0) {
					EngineCore::Vec2 eyePos = { aPos.x + facing.x * 2.5f, aPos.y + facing.y * 2.0f };
					assets.DrawTile("ghosts", tex.faceCol, 20, 16.0f, eyePos, ghostDrawSize * 0.5f);
				}
			}
			else {
				DrawCircle(static_cast<int>(aPos.x), static_cast<int>(aPos.y), m_agents[i].Radius, RED);
			}

			if (m_ctx.ShowPaths) {
				const auto& path = m_aiControllers[i]->Path.CurrentPath;
				size_t startIdx = m_aiControllers[i]->Path.CurrentWaypointIndex;

				if (startIdx < path.size()) {
					DrawLineEx({ aPos.x, aPos.y }, { path[startIdx].x, path[startIdx].y }, 2.0f, YELLOW);
					for (size_t p = startIdx; p + 1 < path.size(); ++p) {
						DrawLineEx({ path[p].x, path[p].y }, { path[p + 1].x, path[p + 1].y }, 2.0f, ORANGE);
						DrawCircle(static_cast<int>(path[p].x), static_cast<int>(path[p].y), 3.5f, YELLOW);
					}
					DrawCircle(static_cast<int>(path.back().x), static_cast<int>(path.back().y), 5.0f, RED);
				}
				DrawLineEx({ aPos.x, aPos.y }, { aPos.x + facing.x * 24.0f, aPos.y + facing.y * 24.0f }, 2.0f, SKYBLUE);
			}
		}


		bool visible = (m_invulnTimer <= 0.0f) || (static_cast<int>(m_invulnTimer * 10.0f) % 2 == 0);
		if (visible || m_dashTimer > 0.0f) {
			EngineCore::Vec2 pPos = m_playerPhysics.GetPosition();
			Color playerCol = (m_dashTimer > 0.0f) ? SKYBLUE : YELLOW;
			DrawCircle(static_cast<int>(pPos.x), static_cast<int>(pPos.y), tileSize * 0.35f, playerCol);
		}

		for (const auto& wave : m_empWaves) {
			unsigned char a = static_cast<unsigned char>(std::clamp(wave.alpha, 0.0f, 1.0f) * 255.0f);
			DrawRing(Vector2{ wave.origin.x, wave.origin.y }, wave.radius - 6.0f, wave.radius, 0.0f, 360.0f, 48, Color{ 90,210,255,a });
			DrawCircleLines(static_cast<int>(wave.origin.x), static_cast<int>(wave.origin.y), wave.radius * 0.85f, Color{ 200,245,255,static_cast<unsigned char>(a * 0.6f) });
		}

		EndMode2D();

		if (m_ctx.EnableFogOfWar && m_fogMask.id > 0) {
			float revealAlpha = 0.0f;
			if (m_fogRevealTimer > 0.0f && m_fogRevealDuration > 0.0f) {
				float elapsed = m_fogRevealDuration - m_fogRevealTimer;
				float fadeOut = std::clamp(elapsed / 0.35f, 0.0f, 1.0f);
				float fadeIn = std::clamp(m_fogRevealTimer / 0.75f, 0.0f, 1.0f);
				revealAlpha = std::min(fadeOut, fadeIn);
			}

			unsigned char ambient = static_cast<unsigned char>(revealAlpha * 255.0f);

			BeginTextureMode(m_fogMask);
			ClearBackground(Color{ ambient,ambient,ambient,255 });
			BeginMode2D(m_camera);
			BeginBlendMode(BLEND_ADDITIVE);

			EngineCore::Vec2 pPos = m_playerPhysics.GetPosition();
			DrawCircleGradient(Vector2{ pPos.x, pPos.y }, m_ctx.VisionRadius, Color{ 255,255,255,255 }, Color{ 0,0,0,0 });

			for (const auto& gen : m_genEffects) {
				if (!gen.shuttingDown && !gen.finished) {
					EngineCore::Vec2 gPos = m_map.GridToWorldCenter(gen.col, gen.row);
					DrawCircleGradient(Vector2{ gPos.x, gPos.y }, m_ctx.VisionRadius * 0.45f, Color{ 255,255,255,255 }, Color{ 0,0,0,0 });
				}
			}

			EndBlendMode();
			EndMode2D();
			EndTextureMode();

			BeginBlendMode(BLEND_MULTIPLIED);
			Rectangle source = { 0.0f, 0.0f, static_cast<float>(m_fogMask.texture.width), -static_cast<float>(m_fogMask.texture.height) };
			Rectangle destination = { 0.0f, 0.0f, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()) };
			DrawTexturePro(m_fogMask.texture, source, destination, Vector2{ 0.0f,0.0f }, 0.0f, WHITE);
			EndBlendMode();
		}
	}

	void PlayingState::DrawAbilityHUD(const std::vector<AbilitySlot>& abilities) {
		const int slotSize = 80;
		const int spacing = 18;
		const int totalWidth = static_cast<int>(abilities.size()) * slotSize + static_cast<int>(abilities.size() - 1) * spacing;
		const int startX = (GetScreenWidth() - totalWidth) / 2;
		const int startY = GetScreenHeight() - slotSize - 22;

		for (size_t i = 0; i < abilities.size(); ++i) {
			const auto& ab = abilities[i];
			int x = startX + static_cast<int>(i) * (slotSize + spacing);
			bool ready = (ab.cooldown <= 0.0f);

			DrawRectangle(x, startY, slotSize, slotSize, Color{ 16,20,30,220 });
			if (!ready && ab.maxCooldown > 0.0f) {
				float ratio = std::clamp(ab.cooldown / ab.maxCooldown, 0.0f, 1.0f);
				int fillH = static_cast<int>(slotSize * ratio);
				DrawRectangle(x, startY + (slotSize - fillH), slotSize, fillH, Color{ 0,0,0,175 });
			}

			Color borderCol = ready ? ab.accentColour : Color{ 70,80,100,255 };
			DrawRectangleLinesEx(Rectangle{ (float)x, (float)startY, (float)slotSize, (float)slotSize }, 2.0f, borderCol);

			DrawText(ab.name, x + (slotSize - MeasureText(ab.name, 12)) / 2, startY + 8, 12, ready ? RAYWHITE : GRAY);
			if (!ready) {
				const char* cdText = TextFormat("%.1f", ab.cooldown);
				DrawText(cdText, x + (slotSize - MeasureText(cdText, 18)) / 2, startY + 24, 18, GOLD);
			}

			DrawText(ab.keyLabel, x + (slotSize - MeasureText(ab.keyLabel, 10)) / 2, startY + slotSize - 13, 10, LIGHTGRAY);

		}
	}

	void PlayingState::DrawHUD() {
		const float screenW = static_cast<float>(GetScreenWidth());
		const float screenH = static_cast<float>(GetScreenHeight());
		const float uiScale = screenH / m_ctx.VirtualHeight;

		auto S = [&](float v) {return static_cast<int>(v * uiScale);};

		int activeGens = 0;
		for (const auto& g : m_genEffects) {
			if (!g.shuttingDown && !g.finished) activeGens++;
		}

		const int fontSize = S(22);
		const int topY = S(14);

		DrawText(TextFormat("LEVEL: %d", m_ctx.Level), 20, 14, 22, RAYWHITE);
		DrawText(TextFormat("SCORE: %06d", m_ctx.Score), 170, 14, 22, GOLD);
		DrawText(TextFormat("HIGHEST LEVEL: %06d", m_ctx.HighScore), 850, 14, 22, Color{ 90,210,255,255 });
		DrawText(TextFormat("CORES LEFT: %d", activeGens), 390, 14, 22, SKYBLUE);
		DrawText(TextFormat("LIVES: %d", m_ctx.Lives), GetScreenWidth() - 140, 14, 22, YELLOW);

		if (m_levelCleared) {
			int w = GetScreenWidth();
			int h = GetScreenHeight();
			const char* clearText = TextFormat("SECTOR %d COMPLETED!", m_ctx.Level);
			DrawRectangle(0, h / 2 - 45, w, 90, Color{ 0,0,0,190 });
			DrawText(clearText, (w - MeasureText(clearText, 40)) / 2, h / 2 - 20, 40, GREEN);
		}

		DrawAbilityHUD({
		{ "DASH",  "[SPACE]", m_dashCooldown, m_dashMaxCooldown, SKYBLUE },
		{ "PULSE", "[E]",     2.4f, 8.0f, GOLD },
		{ "SONAR", "[Q]",     0.0f, 6.0f, GREEN }
			});
	}

	void PlayingState::DrawDebugImGui() {
		rlImGuiBegin();
		ImGui::Begin("Debug Menu [TAB]");
		ImGui::SeparatorText("Game Settings");
		ImGui::Text("FPS: %d", GetFPS());
		ImGui::Checkbox("Show NavMesh", &m_ctx.ShowNavMesh);
		ImGui::Checkbox("Show A* Paths", &m_ctx.ShowPaths);
		ImGui::Checkbox("Fog of War", &m_ctx.EnableFogOfWar);
		if (ImGui::InputScalar("Seed", ImGuiDataType_U32, &m_ctx.Seed, nullptr, nullptr, "%u", ImGuiInputTextFlags_EnterReturnsTrue)) {
			ResetLevel();
		}
		static float masterVolume = 1.0f;
		float volPercent = masterVolume * 100.0f;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::SliderFloat("##MasterVolume", &volPercent, 0.0f, 100.0f, "Volume: %.0f%%")) {
			masterVolume = volPercent / 100.0f;
			SetMasterVolume(masterVolume);
		}

		ImGui::SeparatorText("AI Agents");
		if (ImGui::SliderFloat("Agent Speed", &m_ctx.BaseAISpeed, 50.0f, 300.0f)) {
			for (auto& agent : m_agents) {
				agent.MaxSpeed = m_ctx.BaseAISpeed;
			}
		}

		if (ImGui::BeginTable("AgentStatesTable", 4, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
			ImGui::TableSetupColumn("Agent", ImGuiTableColumnFlags_WidthFixed, 55.0f);
			ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 95.0f);
			ImGui::TableSetupColumn("Distance / LOS");
			ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 48.0f);
			ImGui::TableHeadersRow();

			for (size_t i = 0; i < m_aiControllers.size(); ++i) {
				const auto& ai = *m_aiControllers[i];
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
					m_aiControllers[i]->Stun(2.5f);
				}

				ImGui::PopID();
			}

			ImGui::EndTable();
		}

		ImGui::SeparatorText("Player");
		ImGui::Checkbox("Enable God Mode", &m_ctx.GodMode);
		ImGui::SliderFloat("Player Speed", &m_ctx.PlayerSpeed, 50.0f, 300.0f);
		if (m_ctx.EnableFogOfWar) {
			ImGui::SliderFloat("Vision Radius", &m_ctx.VisionRadius, 80.0f, 450.0f);
		}

		ImGui::SeparatorText("Generators");
		if (ImGui::Button("Trigger Gen Shutdown")) {
			for (auto& gen : m_genEffects) {
				if (!gen.shuttingDown && !gen.finished) {
					gen.shuttingDown = true;
					gen.deathTimer = 0.0f;
					break;
				}
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Shutdown All Gens")) {
			for (auto& gen : m_genEffects) {
				if (!gen.shuttingDown && !gen.finished) {
					gen.shuttingDown = true;
					gen.deathTimer = 0.0f;
				}
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Restore All")) {
			for (auto& gen : m_genEffects) {
				gen.shuttingDown = false;
				gen.deathTimer = 0.0f;
				gen.finished = false;
			}
		}

		ImGui::SeparatorText("Session");
		if (ImGui::Button("Next Level")) {
			m_ctx.Level++;
			m_ctx.Seed++;
			ResetLevel();
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset Run")) {
			m_ctx.ResetNewRun();
			m_ctx.ShowNavMesh = false;
			m_ctx.ShowPaths = false;
			ResetLevel();
		}

		ImGui::End();
		rlImGuiEnd();
	}