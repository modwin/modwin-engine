#ifndef MODWIN_ENGINE_NPCSPRITE_H
#define MODWIN_ENGINE_NPCSPRITE_H
#include <memory>

#include "MapEntityDefinition.h"
#include "NpcBrain.h"
#include "Sprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class EnemySprite : public Sprite
	{
		public:
			EnemySprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, const SavedEntityState& state,
				std::size_t index);

			void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const override;

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

			void SetTarget(const ModwinVec2& target, bool hasTarget);

			void SetConfig(const NpcConfig& config) { m_Config = config; }

		private:
			NpcState m_State = NpcState::Idle;
			NpcConfig m_Config;
			std::unique_ptr<INpcBrain> m_Brain;
			float m_TimeInState = 0.0F;
			float m_AttackCooldownRemaining = 0.0F;
			int m_Hp;
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_NPCSPRITE_H
