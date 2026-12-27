#include "game/NpcBrain.h"

namespace Modwin
{
	NpcIntent NpcBrain::Decide(const NpcObservation& obs, NpcState currentState, const NpcConfig& config)
	{
		return NpcIntent{};
	}

	void NpcBrain::Update(float deltaTime, Vector2D position)
	{
	}
}
