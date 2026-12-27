#pragma once

#include <game/Sprite.h>
#include "MapEntityDefinition.h"


namespace Modwin
{
	class TriggerSprite : public Sprite
	{
		public:
			TriggerSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, const SavedEntityState& state,
				std::size_t index);

		private:
			ModwinRect m_Bounds;
			bool m_Activated = false;
			std::string m_TextId;
			std::string m_SfxId;
	};
}
