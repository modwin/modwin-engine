#pragma once

#include "Sprite.h"
#include "NpcBrain.h"

#include <cstdint>
#include <string_view>

namespace Modwin
{
	constexpr ModwinVec2 FacingRowToDirection(uint32_t facingRow) noexcept
	{
		constexpr ModwinVec2 kDirections[4] = {
			{ 0.0F, -1.0F },
			{ -1.0F, 0.0F },
			{ 0.0F, 1.0F },
			{ 1.0F, 0.0F }
		};
		return (facingRow < 4U) ? kDirections[facingRow] : ModwinVec2{ 0.0F, 1.0F };
	}

	enum class ProjectileType
	{
		None,
		Arrow,
		Spell,
		LootDrop
	};

	struct ProjectileSpawnInfo
	{
		ProjectileType type = ProjectileType::None;
		ModwinVec2 position{};
		ModwinVec2 direction{};
		ModwinEntityHandle instigator = MODWIN_INVALID_ENTITY_HANDLE;
		Faction faction = Faction::Friendly;
		int damageOverride = -1;
	};

	struct ProjectileSpec
	{
		enum class ProjectileImpact
		{
			DamageAndDestroy,
			StickThenExpire,
			SpawnCollectible,
			None,
		};

		const char* textureId = "";
		const char* spawnSfxId = "";
		const char* hitEntitySfxId = "";
		const char* hitWorldSfxId = "";
		float speed = 320.0F;
		float maxDistance = 360.0F;
		ModwinVec2 spriteSize{ 32.0F, 32.0F };
		ModwinVec2 collisionOffset{ 8.0F, 8.0F };
		ModwinVec2 collisionSize{ 16.0F, 16.0F };
		int frameCount = 1;
		int frameDurationMs = 80;
		int damage = 0;
		ProjectileImpact impact = ProjectileImpact::None;
	};

	const ProjectileSpec& GetProjectileSpec(ProjectileType projectileType) noexcept;

	[[nodiscard]] inline std::string_view ProjectileTypeToString(ProjectileType weapon) noexcept
	{
		switch (weapon)
		{
		case ProjectileType::Arrow: return "arrow";
		case ProjectileType::LootDrop: return "loot_drop";
		case ProjectileType::Spell: return "spell";
		default: return "none";
		}
	}

	[[nodiscard]] inline ProjectileType StringToProjectileType(std::string_view str) noexcept
	{
		if (str == "arrow") return ProjectileType::Arrow;
		if (str == "loot_drop") return ProjectileType::LootDrop;
		if (str == "spell") return ProjectileType::Spell;
		return ProjectileType::None;
	}

	class ProjectileSprite : public Sprite
	{
		public:
			ProjectileSprite(const ModwinEngineApi& engine, const ProjectileSpawnInfo& spawnInfo);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

			void OnHitEntity(const ModwinEngineApi& engine) noexcept;

			[[nodiscard]] ModwinEntityHandle GetInstigator() const noexcept { return m_Instigator; }

			[[nodiscard]] Faction GetFaction() const noexcept { return m_Faction; }

			[[nodiscard]] int GetDamage() const noexcept { return m_Damage; }

			[[nodiscard]] ProjectileSpec::ProjectileImpact GetImpact() const noexcept { return m_Spec.impact; }

		private:
			ModwinEntityHandle m_Instigator = MODWIN_INVALID_ENTITY_HANDLE;
			bool m_HasLanded = false;
			bool m_HasPreviousPosition = false;

			ProjectileSpec m_Spec{};
			float m_DistanceTraveled = 0.0F;
			ModwinVec2 m_Direction{};
			ModwinVec2 m_Position{};
			ProjectileType m_ProjectileType = ProjectileType::None;
			Faction m_Faction = Faction::Friendly;
			int m_Damage = 0;
	};
}
