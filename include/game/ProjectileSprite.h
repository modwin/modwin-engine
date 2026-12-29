#pragma once

#include "MapEntityDefinition.h"
#include "Sprite.h"

namespace Modwin
{
	enum class ProjectileType
	{
		Arrow,
		Spell,
		Object,
		None
	};

	struct ProjectileSpec
	{
		const char* projectileTexture = "";
		const char* attackSfxId = "";
		const char* hitEnemySfxId = "";
		const char* hitObjectSfxId = "";
		const float maxSpeed = 320.0F;
		const ModwinVec2 spriteSize{ 32.0F, 32.0F };
		const ModwinVec2 visualOffset{ 0.0F, 0.0F };
		int frameCount = 1;
		int frameDurationMs = 80;
		float reach = 0.0F;
		float hitWidth = 28.0F;
		int damage = 0;
	};

	class ProjectileSprite : public Sprite
	{
		public:
			ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
				const SavedEntityState& state, ModwinEntityHandle entityHandle, ModwinEntityHandle weaponHandle,
				std::size_t index);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			bool m_HasLanded = false;
			int m_Damage = 0;
			ProjectileType m_ProjectileType = ProjectileType::None;
	};
}
