#include <game/CollectibleSprite.h>

namespace Modwin
{
	CollectibleSprite::CollectibleSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index) : Sprite(SpriteType::Collectible, index),
		                                                    m_SpawnPoint(def.authoredPosition.x, def.authoredPosition.y)
	{
	}

	void CollectibleSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
