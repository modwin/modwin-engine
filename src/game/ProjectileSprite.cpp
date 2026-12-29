#include "game/ProjectileSprite.h"

namespace Modwin
{
	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index) : Sprite(SpriteType::Projectile, index)
	{
	}
}
