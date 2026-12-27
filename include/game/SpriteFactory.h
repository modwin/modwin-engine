#ifndef MODWIN_ENGINE_SPRITEFACTORY_H
#define MODWIN_ENGINE_SPRITEFACTORY_H
#include <memory>


#include "MapEntityDefinition.h"
#include "SavedEntityState.h"
#include "Sprite.h"
#include "modwin/abi/ModwinGameApi.h"

namespace Modwin
{
	class SpriteFactory
	{
		public:
			std::unique_ptr<Sprite> CreateSpriteFromDefinition(
				const ModwinEngineApi& engine,
				const MapEntityDefinition& def,
				const SavedEntityState& state,
				size_t savedIndex);
	};
}
#endif //MODWIN_ENGINE_SPRITEFACTORY_H
