#pragma once
#include <memory>
#include "IGameState.h"

class GameStateMachine {
public:
	void ChangeState(std::unique_ptr<IGameState> nextState) {
		if (m_overlay) {
			m_overlay->Exit();
			m_overlay.reset();
		}
		if (m_current) m_current->Exit();
		m_current = std::move(nextState);
		if (m_current) m_current->Enter();
	}

	void PushOverlay(std::unique_ptr<IGameState> overlay) {
		if (m_overlay) m_overlay->Exit();
		m_overlay = std::move(overlay);
		if (m_overlay) m_overlay->Enter();
	}

	void PopOverlay() {
		if (m_overlay) {
			m_overlay->Exit();
			m_overlay.reset();
		}
	}

	void Update(float dt) {
		if (m_overlay) {
			m_overlay->Update(dt, *this);
		}
		else if (m_current) {
			m_current->Update(dt, *this);
		}
	}

	void Draw() {
		if (m_current) m_current->Draw();
		if (m_overlay) m_overlay->Draw();
	}

private:
	std::unique_ptr<IGameState> m_current;
	std::unique_ptr<IGameState> m_overlay;
};
