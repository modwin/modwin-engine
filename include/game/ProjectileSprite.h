#pragma once

#include "MapEntityDefinition.h"
#include "Sprite.h"
#include "NpcBrain.h"

#include <cstddef>

namespace Modwin
{
	enum class ProjectileType
	{
		None,
		Arrow,
		Spell,
		LootDrop
	};

	struct ProjectileSpec
	{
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
	};

	class ProjectileSprite : public Sprite
	{
		public:
			ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, ModwinEntityHandle instigator);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

			const ProjectileSpec& GetProjectileSpec(ProjectileType projectileType) noexcept;

		private:
			ModwinEntityHandle m_Instigator = MODWIN_INVALID_ENTITY_HANDLE;
			bool m_HasLanded = false;

			ProjectileSpec m_ProjectileSpec{};
			float m_DistanceTraveled = 0.0F;
			ModwinVec2 m_Direction{};
			ModwinVec2 m_Position{};
			ProjectileType m_ProjectileType = ProjectileType::None;
			Faction m_Faction = Faction::Friendly;
	};
}
