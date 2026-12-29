#include "game/ProjectileSprite.h"

namespace Modwin
{

	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, ModwinEntityHandle instigator):
		Sprite(SpriteType::Projectile, kUnsavedIndex),
		m_Instigator(instigator)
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

	const ProjectileSpec& ProjectileSprite::GetProjectileSpec(ProjectileType projectileType) noexcept
	{
	}
}
