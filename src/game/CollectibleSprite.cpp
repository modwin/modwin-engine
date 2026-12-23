#include <game/CollectibleSprite.h>

namespace Modwin
{
	CollectibleSprite::CollectibleSprite(const ModwinEngineApi& engine, const SavedEntityState& state,
		size_t index) : Sprite(SpriteType::Collectible, index), m_SpawnPoint(state.position.x, state.position.y)
	{
	}

	void CollectibleSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
