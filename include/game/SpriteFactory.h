#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstddef>
#include <memory>

namespace Modwin
{
	class Sprite;
	struct MapEntityDefinition;
	struct SavedEntityState;

	[[nodiscard]] std::unique_ptr<Sprite> CreateSpriteFromDefinition(
		const ModwinEngineApi& engine,
		const MapEntityDefinition& def,
		const SavedEntityState& state,
		std::size_t savedIndex);
}