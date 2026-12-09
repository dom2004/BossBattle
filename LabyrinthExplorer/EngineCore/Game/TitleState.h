#pragma once
#include "IGameState.h"
#include "GameContext.h"

class TitleState : public IGameState {
public:
	explicit TitleState(GameContext& context) : m_ctx(context) {}
	void Enter() override;
	void Exit() override;
	void Update(float dt, GameStateMachine& machine) override;
	void Draw() override;

private:
	GameContext& m_ctx;
	Music m_titleMusic{};
};
