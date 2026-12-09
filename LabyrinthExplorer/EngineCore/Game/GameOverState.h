#pragma once
#include "IGameState.h"
#include "GameContext.h"

class GameOverState : public IGameState {
public:
	explicit GameOverState(GameContext& context) : m_ctx(context) {}
	void Update(float dt, GameStateMachine& machine) override; 
	void Draw() override;
	void Enter() override;
	void Exit() override;

private:
	GameContext& m_ctx;
	Music m_gameOverMusic{};
};
