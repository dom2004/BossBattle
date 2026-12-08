#pragma once

class GameStateMachine;

class IGameState {
public:
	virtual ~IGameState() = default;
	virtual void Enter() {};
	virtual void Exit() {};
	virtual void Update(float dt, GameStateMachine&) = 0;
	virtual void Draw() = 0;
};
