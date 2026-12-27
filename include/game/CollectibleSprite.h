#pragma once

#include "MapEntityDefinition.h"
#include "Sprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class CollectibleSprite : public Sprite
	{
		public:
			CollectibleSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
				const SavedEntityState& state, std::size_t index);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

		private:
			Vector2D m_SpawnPoint;
	};
}
