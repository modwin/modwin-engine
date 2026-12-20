#include "game/EnemySprite.h"

namespace Modwin
{
	EnemySprite::EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state,
		size_t index) : Sprite(SpriteType::Enemy, index), m_SpawnPoint(state.position.x, state.position.y)
	{
		ModwinEntityCreateInfo info;


	}

	void EnemySprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
