#ifndef MODWIN_ENGINE_WEAPON_H
#define MODWIN_ENGINE_WEAPON_H
namespace Modwin
{
	enum class WeaponType
	{
		Spear, Sword, Bow, None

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
