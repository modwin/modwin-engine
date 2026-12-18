#include "game/Weapon.h"


namespace Modwin
{
	void Weapon::Equip(WeaponType type, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle)
	{
		if (type == m_Type)
		{
			return;
		}
		Cancel(engine, playerHandle);
		m_Type = type;
	}

	bool Weapon::TryAttack(const ModwinEngineApi& engine, ModwinEntityHandle playerHandle, ModwinVec2 playerPos,
		uint32_t facingRow)
	{
		if (m_Type == WeaponType::None || IsAttacking()) return false;
		const auto spec = GetWeaponSpec(m_Type);
		engine.set_entity_texture(engine.engine_context, playerHandle, spec.playerTexture);
		ModwinEntityCreateInfo createInfo{};
		createInfo.position = {playerPos.x + spec.visualOffset.x, playerPos.y + spec.visualOffset.y};
		createInfo.sprite_size = spec.spriteSize;
		createInfo.texture_id = spec.weaponTexture;
		createInfo.flags = 0U;
		engine.create_entity(engine.engine_context, &createInfo);
		return true;
	}
}

