#ifndef MODWIN_ENGINE_WEAPON_H
#define MODWIN_ENGINE_WEAPON_H
#include "modwin/abi/ModwinGameApi.h"

#include <string_view>
#include <string>
#include <cstdint>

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
		ModwinVec2 spriteSize{ 64.0F, 64.0F };
		ModwinVec2 visualOffset{ 0.0F, 0.0F };
		float reach = 0.0F;
		float hitWidth = 28.0F;
		bool isRanged = false;
	};

	inline const WeaponSpec& GetWeaponSpec(WeaponType type) noexcept
	{
		static constexpr WeaponSpec kNone{};
		static constexpr WeaponSpec kSword{
			"longsword", "player_slash", "sword_attack", 6, 70, { 192.0F, 192.0F }, { -64.0F, -64.0F }, 52.0F, 40.0F,
			false
		};
		static constexpr WeaponSpec kSpear{
			"spear", "player_thrust", "sword_attack", 8, 65, { 64.0F, 64.0F }, { 0.0F, 0.0F }, 64.0F, 24.0F, false
		};
		static constexpr WeaponSpec kBow{
			"bow", "player_bow", "sword_attack", 13, 55, { 64.0F, 64.0F }, { 0.0F, 0.0F }, 0.0F, 0.0F, true
		};

		switch (type)
		{
		case WeaponType::Sword: return kSword;
		case WeaponType::Spear: return kSpear;
		case WeaponType::Bow: return kBow;
		default: return kNone;
		}
	}

	[[nodiscard]] inline std::string_view WeaponTypeToString(WeaponType weapon) noexcept
	{
		switch (weapon)
		{
		case WeaponType::Bow: return "bow";
		case WeaponType::Spear: return "spear";
		case WeaponType::Sword: return "sword";
		default: return "none";
		}
	}

	[[nodiscard]] inline WeaponType StringToWeaponType(std::string_view str) noexcept
	{
		if (str == "bow") return WeaponType::Bow;
		if (str == "spear") return WeaponType::Spear;
		if (str == "sword") return WeaponType::Sword;
		return WeaponType::None;
	}

	class Weapon
	{
		public:
			Weapon() = default;

			explicit Weapon(const WeaponType type) noexcept : m_Type(type)
			{
			}

			void Equip(WeaponType type, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle);

			bool TryAttack(const ModwinEngineApi& engine, ModwinEntityHandle playerHandle,
				ModwinVec2 playerPos, uint32_t facingRow);

			[[nodiscard]] bool IsAttacking() const noexcept { return m_AttackTimer > 0.0F; }

			[[nodiscard]] WeaponType GetType() const noexcept { return m_Type; };

			void Cancel(const ModwinEngineApi& engine, ModwinEntityHandle playerHandle = MODWIN_INVALID_ENTITY_HANDLE);

			void Update(float deltaSeconds, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle);

		private:
			float m_AttackTimer = 0.0F;
			WeaponType m_Type = WeaponType::None;
			ModwinEntityHandle m_OverlayHandle = MODWIN_INVALID_ENTITY_HANDLE;
	};
}

#endif //MODWIN_ENGINE_WEAPON_H
