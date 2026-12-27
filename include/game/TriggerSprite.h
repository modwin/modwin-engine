#ifndef MODWIN_ENGINE_INTERACTABLESPRITE_H
#define MODWIN_ENGINE_INTERACTABLESPRITE_H
#include <game/Sprite.h>

#include "MapEntityDefinition.h"
#include "physics/Vector2D.h"


namespace Modwin
{
	class TriggerSprite : public Sprite
	{
		public:
			TriggerSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, const SavedEntityState& state,
				std::size_t index);

		private:
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_INTERACTABLESPRITE_H
