#pragma once
#include "IGameState.h"
#include "GameContext.h"

class PauseState : public IGameState {
public:
	explicit PauseState(GameContext& context) : m_ctx(context) {}
	void Update(float dt, GameStateMachine& machine) override;
	void Draw() override;

private:
	GameContext& m_ctx;
};
