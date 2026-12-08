#pragma once
#include "IGameState.h"
#include "GameContext.h"

class TitleState : public IGameState {
public:
	explicit TitleState(GameContext& context) : m_ctx(context) {}
	void Update(float dt, GameStateMachine& machine) override;
	void Draw() override;

private:
	GameContext& m_ctx;
};
