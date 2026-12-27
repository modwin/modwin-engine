#include "game/INpcBrain.h"

namespace Modwin
{
	NpcIntent INpcBrain::Decide(const NpcObservation& obs, NpcState currentState, const NpcConfig& config)
	{
		return NpcIntent{};
	}

	void INpcBrain::Update(float deltaTime, Vector2D position)
	{
	}
}
