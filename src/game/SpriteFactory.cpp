#include "game/SpriteFactory.h"

#include "game/CollectibleSprite.h"
#include "game/EnemySprite.h"
#include "game/MapEntityDefinition.h"
#include "game/PlayerSprite.h"
#include "game/SavedEntityState.h"
#include "game/Sprite.h"
#include "game/TriggerSprite.h"

namespace Modwin
{
	std::unique_ptr<Sprite> CreateSpriteFromDefinition(
		const ModwinEngineApi& engine,
		const MapEntityDefinition& def,
		const SavedEntityState& state,
		std::size_t savedIndex)
	{
		if (def.archetype == "player")
		{
			return std::make_unique<PlayerSprite>(engine, def, state, savedIndex);
		}
		if (def.archetype == "enemy")
		{
			return std::make_unique<EnemySprite>(engine, def, state, savedIndex);
		}
		if (def.archetype == "sword" || def.archetype == "collectible")
		{
			return std::make_unique<CollectibleSprite>(engine, def, state, savedIndex);
		}
		if (def.archetype == "house_door" || def.archetype == "door" || def.archetype == "trigger")
		{
			return std::make_unique<TriggerSprite>(engine, def, state, savedIndex);
		}
		return nullptr;
	}
}