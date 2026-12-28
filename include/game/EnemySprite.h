#ifndef MODWIN_ENGINE_NPCSPRITE_H
#define MODWIN_ENGINE_NPCSPRITE_H
#include <memory>

#include "MapEntityDefinition.h"
#include "NpcBrain.h"
#include "Sprite.h"

namespace Modwin
{
	struct EnemySpecs
	{
		static constexpr float ACCELERATION = 1200.0F;
		static constexpr float DECELERATION = 1600.0F;
		static constexpr ModwinVec2 COLLISION_OFFSET = { 15.0F, 20.0F };
		static constexpr ModwinVec2 COLLISION_SIZE = { 24.0F, 24.0F };
		static constexpr float MAXIMUM_SPEED = 180.0F;
		static constexpr std::uint32_t FLIP_MODE = MODWIN_FLIP_NONE;
		static constexpr ModwinVec2 SPRITE_SIZE = { 32.0F, 32.0F };
		static constexpr std::uint32_t STRUCT_SIZE = sizeof(ModwinEntityCreateInfo);
		static constexpr std::uint32_t ENTITY_FLAG = MODWIN_ENTITY_HAS_KINEMATIC_BODY;
		static constexpr float HURT_FLASH_DURATION = 0.15F;
	};

	class EnemySprite : public Sprite
	{
		public:
			EnemySprite(
				const ModwinEngineApi& engine,
				const MapEntityDefinition& def,
				const SavedEntityState& state,
				std::size_t index,
				std::unique_ptr<INpcBrain> brain = std::make_unique<SimpleFsmBrain>());

			void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const override;

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

			void SetTarget(ModwinVec2 target, bool hasTarget) noexcept;

			void SetConfig(const NpcConfig& config) { m_Config = config; }

			void SetBrain(std::unique_ptr<INpcBrain> brain) noexcept { m_Brain = std::move(brain); }

			[[nodiscard]] NpcState GetState() const noexcept { return m_State; }

			void TakeDamage(int amount, const ModwinEngineApi& engine, float deltaSeconds);

		private:
			NpcState m_State = NpcState::Idle;
			NpcConfig m_Config;
			std::unique_ptr<INpcBrain> m_Brain;

			ModwinVec2 m_HomePosition{};
			ModwinVec2 m_TargetPosition{};
			bool m_HasTarget = false;

			float m_TimeInState = 0.0F;
			float m_AttackCooldownRemaining = 0.0F;
			int m_Hp = 1;
			float m_HurtFlashTimer = 0.0F;
			int m_MaxHp = 1;

			std::uint32_t m_FacingRow = 2U;
			std::string m_PrimarySfxId;
			std::string m_HitSfxId;
			int m_MoveFrameCount = 3;
			int m_MoveFrameMs = 120;
			std::string m_TextureId;
			std::string m_HurtTextureId;
			int m_AttackDamage = 0;
	};
}
#endif //MODWIN_ENGINE_NPCSPRITE_H
