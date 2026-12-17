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
		case WeaponType::Bow: return "Bow";
		case WeaponType::Spear: return "Spear";
		case WeaponType::Sword: return "Sword";
		default: return "None";
		}
	}
}

#endif //MODWIN_ENGINE_WEAPON_H
