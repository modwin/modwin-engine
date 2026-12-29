#ifndef MODWIN_ENGINE_WEAPON_H
#define MODWIN_ENGINE_WEAPON_H
#include "modwin/abi/ModwinGameApi.h"

#include <string_view>
#include <string>
#include <cstdint>

#include "ProjectileSprite.h"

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
		const char* attackSfxId = "";
		const char* hitEnemySfxId = "";
		const char* hitObjectSfxId = "";
		int windupFrames = 0;
		int activeFrames = 0;
		int frameCount = 1;
		int frameDurationMs = 80;
		ModwinVec2 spriteSize{ 64.0F, 64.0F };
		ModwinVec2 visualOffset{ 0.0F, 0.0F };
		float reach = 0.0F;
		float hitWidth = 28.0F;
		bool isRanged = false;
		int damage = 0;
	};

	const WeaponSpec& GetWeaponSpec(WeaponType type) noexcept;

	[[nodiscard]] inline std::string_view WeaponTypeToString(WeaponType weapon) noexcept
	{
		switch (weapon)
		{
		case WeaponType::Bow: return "bow";
		case WeaponType::Spear: return "spear";
		case WeaponType::Sword: return "longsword";
		default: return "none";
		}
	}

	[[nodiscard]] inline WeaponType StringToWeaponType(std::string_view str) noexcept
	{
		if (str == "bow") return WeaponType::Bow;
		if (str == "spear") return WeaponType::Spear;
		if (str == "longsword") return WeaponType::Sword;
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

			[[nodiscard]] bool ConsumePendingProjectile(ProjectileSpawnInfo& outSpawnInfo) noexcept;

			[[nodiscard]] bool IsAttacking() const noexcept { return m_AttackTimer > 0.0F; }

			[[nodiscard]] bool IsActiveFrame() const noexcept;

			[[nodiscard]] bool GetHitbox(const ModwinRect& attackerBounds, ModwinRect& outHitbox) const noexcept;

			bool RegisterHit(const ModwinEngineApi& engine) noexcept;

			[[nodiscard]] WeaponType GetType() const noexcept { return m_Type; };

			[[nodiscard]] int GetDamage() const noexcept { return m_Damage; }

			void Cancel(const ModwinEngineApi& engine, ModwinEntityHandle playerHandle = MODWIN_INVALID_ENTITY_HANDLE);

			void Update(float deltaSeconds, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle);

		private:
			bool m_ProjectileSpawned = false;
			bool m_HasPendingProjectile = false;
			ProjectileSpawnInfo m_PendingProjectile{};
			ModwinVec2 m_AttackStartPos{};
			bool m_SwingHasHit = false;
			float m_AttackTimer = 0.0F;
			uint32_t m_AttackFacingRow = 2U;
			WeaponType m_Type = WeaponType::None;
			ModwinEntityHandle m_OverlayHandle = MODWIN_INVALID_ENTITY_HANDLE;
			int m_Damage = 0;
	};
}

#endif //MODWIN_ENGINE_WEAPON_H
