#include "game/ProjectileSprite.h"

namespace Modwin
{
	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index, ModwinEntityHandle entityHandle,
		ModwinEntityHandle weaponHandle) : Sprite(SpriteType::Projectile, index)
	{
		if (entityHandle && weaponHandle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			return;
		}

		ModwinEntityHandle handle = MODWIN_INVALID_ENTITY_HANDLE;
		ModwinEntityCreateInfo createInfo{};
		if (entityHandle != MODWIN_INVALID_ENTITY_HANDLE)
		{
			// Creates ProjectileSprite entity when source is entityHandle
			handle = engine.create_entity(engine.engine_context, &createInfo);
		}

		if (weaponHandle != MODWIN_INVALID_ENTITY_HANDLE)
		{
			// Creates ProjectileSprite entity when source is weaponHandle
			handle = engine.create_entity(engine.engine_context, &createInfo);
		}
		SetHandle(handle);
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
