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
		return true;
	}
}

