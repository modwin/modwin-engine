#ifndef MODWIN_ENGINE_NPCSPRITE_H
#define MODWIN_ENGINE_NPCSPRITE_H
#include "Sprite.h"

namespace Modwin
{
	class EnemySprite : public Sprite
	{
		public:
			EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state, size_t index) : Sprite(SpriteType::Player, index), m_SpawnPoint()
			{
			}

			virtual void Update(float deltaSeconds, const ModwinEngineApi& engine)
			{
			}

		private:
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_NPCSPRITE_H
