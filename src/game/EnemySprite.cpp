#include "game/EnemySprite.h"

Modwin::EnemySprite::EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state,
	size_t index) : Sprite(SpriteType::Player, index), m_SpawnPoint()
{
}

void Modwin::EnemySprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
{
}
