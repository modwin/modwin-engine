#pragma once

#include "MapEntityDefinition.h"
#include "Sprite.h"
#include <cstddef>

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
			ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			ModwinEntityHandle m_Instigator = MODWIN_INVALID_ENTITY_HANDLE;
			bool m_HasLanded = false;
			int m_Damage = 0;
			ModwinVec2 m_Position{};
			ProjectileType m_ProjectileType = ProjectileType::None;
	};
}
