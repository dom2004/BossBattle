#pragma once
#include <vector>
#include <memory>
#include "IGameState.h"
#include "GameContext.h"
#include "EngineCore/World/GridMap.h"
#include "EngineCore/AI/Agent.h"
#include "EngineCore/AI/PhysicsObject.h"
#include "EngineCore/AI/NavMesh.h"
#include "EngineCore/AI/AIController.h"

struct PlayerTarget : public EngineCore::ITargetable {
	EngineCore::Vec2 Position{ 0.0f, 0.0f };
	EngineCore::Vec2 GetTargetPosition() const override { return Position; }
};

struct GeneratorEffects {
	int col;
	int row;
	bool shuttingDown = false; 
	float deathTimer = 0.0f;
	bool finished = false; 
};

struct EMPShockwave {
	EngineCore::Vec2 origin; 
	float radius = 0.0f;
	float maxRadius = 400.0f;
	float alpha = 1.0f;
};

struct AbilitySlot {
	const char* name;
	const char* keyLabel;
	float cooldown = 0.0f;
	float maxCooldown = 5.0f;
	Color accentColour = SKYBLUE;
};

class PlayingState : public IGameState {
public:
	explicit PlayingState(GameContext& context);
	void Enter() override;
	void Exit() override;
	void Update(float dt, GameStateMachine& machine) override;
	void Draw() override; 

private:
	void ResetLevel();
	void SpawnAgents();
	void SyncGenerators();
	void RandomiseGenerators(int count = 4, int minTileSpacing = 6);
	void DrawWorld();
	void DrawHUD();
	void DrawAbilityHUD(const std::vector<AbilitySlot>& abilities);
	void DrawDebugImGui();

	GameContext& m_ctx;
	EngineCore::GridMap m_map;
	EngineCore::NavMesh m_navMesh;
	EngineCore::PhysicsObject m_playerPhysics;
	PlayerTarget m_playerTarget;
	RenderTexture2D m_fogMask{ 0 };
	std::vector<EMPShockwave> m_empWaves;
	Sound m_sfxGenShutdown{};
	Sound m_sfxEMPBlast{};
	Sound m_sfxPlayerDamage{};
	Music m_gameMusic{};
	EngineCore::Vec2 m_lastMoveDir{ 1.0f,0.0f };

	std::vector<std::unique_ptr<EngineCore::AIController>> m_aiControllers;
	std::vector<EngineCore::Agent> m_agents;
	std::vector<GeneratorEffects> m_genEffects;

	float m_invulnTimer = 0.0f;
	float m_levelClearTimer = 0.0f;
	bool m_levelCleared = false;
	float m_fogRevealTimer = 0.0f;
	float m_fogRevealDuration = 1.5;
	float m_dashCooldown = 0.0f;
	float m_dashTimer = 0.0f; 
	const float m_dashMaxCooldown = 4.0f;
	const float m_dashDuration = 0.16f;
	const float m_dashSpeedMultiplier = 3.2f; 
};