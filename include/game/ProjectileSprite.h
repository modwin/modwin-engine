#ifndef MODWIN_ENGINE_PROJECTILESPRITE_H
#define MODWIN_ENGINE_PROJECTILESPRITE_H
#include "MapEntityDefinition.h"
#include "Sprite.h"

namespace Modwin
{
	enum class ProjectileType
	{
		Arrow,
		Spell,
		Object,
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
				const SavedEntityState& state,
				std::size_t index);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			bool m_HasLanded = false;
	};
}
#endif //MODWIN_ENGINE_PROJECTILESPRITE_H
