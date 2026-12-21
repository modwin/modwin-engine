#ifndef MODWIN_ENGINE_NPCSPRITE_H
#define MODWIN_ENGINE_NPCSPRITE_H
#include "Sprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class EnemySprite : public Sprite
	{
		public:
			EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state, size_t index);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_NPCSPRITE_H
