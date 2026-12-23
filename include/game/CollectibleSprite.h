#ifndef MODWIN_ENGINE_WEAPONSPRITE_H
#define MODWIN_ENGINE_WEAPONSPRITE_H
#include "Sprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class CollectibleSprite : public Sprite
	{
		public:
			CollectibleSprite(const ModwinEngineApi& engine, const SavedEntityState& state,
				size_t index);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_WEAPONSPRITE_H
