#include "game/EnemySprite.h"

namespace Modwin
{
	EnemySprite::EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state,
		size_t index) : Sprite(SpriteType::Player, index), m_SpawnPoint(state.position.x, state.position.y)
	{


	}

	void EnemySprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
