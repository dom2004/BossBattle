#pragma once
#include "EngineCore/Math/Vec2.h"

namespace EngineCore {
	class ITargetable {
	public:
		virtual ~ITargetable() = default;
		virtual Vec2 GetTargetPosition() const = 0;
	};
}
