#pragma once
#include "IGameState.h"
#include "GameContext.h"
#include "raylib.h"

class SettingsState : public IGameState
{
public:
	explicit SettingsState(GameContext& context) : m_ctx(context) {}
	void Enter() override;
	void Update(float dt, GameStateMachine& machine) override;
	void Draw() override;

private:
	GameContext& m_ctx;
	float m_masterVolume = 1.0f;
	bool m_dragging = false;
};

