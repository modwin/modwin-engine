#include "game/NpcBrain.h"

namespace Modwin
{
	NpcIntent SimpleFsmBrain::Decide(const NpcObservation& obs, NpcState currentState, const NpcConfig& config)
	{
		return NpcIntent{};
	}

	void SimpleFsmBrain::Update(float deltaTime, ModwinVec2 position)
	{
	}
}
