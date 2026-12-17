#ifndef MODWIN_ENGINE_WEAPON_H
#define MODWIN_ENGINE_WEAPON_H
#include "physics/Vector2D.h"

namespace Modwin
{
	enum class WeaponType
	{
		Spear, Sword, Bow, None

	};

	struct WeaponSpec
	{
		const char* weaponTexture = "";
		const char* playerTexture = "player";
		const char* sfxId = "";
		int frameCount = 1;
		int frameDurationMs = 80;
		ModwinVec2 spriteSize{64.0F, 64.0F};
		ModwinVec2 visualOffset{0.0F, 0.0F};
		float reach = 0.0F;
		float hitWidth = 28.0F;
		bool isRanged = false;
	};

	[[nodiscard]] static std::string_view WeaponTypeToString(WeaponType weapon) noexcept
	{
		switch (weapon)
		{
		case WeaponType::Bow: return "bow";
		case WeaponType::Spear: return "spear";
		case WeaponType::Sword: return "sword";
		default: return "None";
		}
	}

	[[nodiscard]] static WeaponType StringToWeaponType(std::string_view str) noexcept
	{
		std::string lower(str);
		if (lower == "bow")   return WeaponType::Bow;
		if (lower == "spear") return WeaponType::Spear;
		if (lower == "sword") return WeaponType::Sword;
		return WeaponType::None;
	}
}

#endif //MODWIN_ENGINE_WEAPON_H
