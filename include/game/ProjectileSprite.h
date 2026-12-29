#ifndef MODWIN_ENGINE_PROJECTILESPRITE_H
#define MODWIN_ENGINE_PROJECTILESPRITE_H
#include "MapEntityDefinition.h"
#include "Sprite.h"

namespace Modwin
{
	class ProjectileSprite : public Sprite
	{
		public:
			ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, const SavedEntityState& state,
				std::size_t index);

		private:
	};
}
#endif //MODWIN_ENGINE_PROJECTILESPRITE_H
