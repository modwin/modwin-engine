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
		int frameCount = 1;
		int frameDurationMs = 80;
		ModwinVec2 spriteSize{ 64.0F, 64.0F };
		ModwinVec2 visualOffset{ 0.0F, 0.0F };
		float reach = 0.0F;
		float hitWidth = 28.0F;
		bool isRanged = false;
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
