#include "game/ProjectileSprite.h"

namespace Modwin
{

	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def):
		Sprite(SpriteType::Projectile, kUnsavedIndex)
	{
	}

	void ProjectileSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
		const ModwinEntityHandle handle = GetHandle();
		if (handle == MODWIN_INVALID_ENTITY_HANDLE || engine.get_entity_position == nullptr)
		{
			return;
		}
		if (!m_HasLanded)
		{
			return;
		}
	}
}
