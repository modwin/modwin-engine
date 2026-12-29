#ifndef MODWIN_ENGINE_ENTITYSPRITE_H
#define MODWIN_ENGINE_ENTITYSPRITE_H
#include "MapEntityDefinition.h"
#include "Sprite.h"
#include "Weapon.h"
#include "physics/Vector2D.h"
#include <string>

namespace Modwin
{
	struct PlayerSpecs
	{
		static constexpr float ACCELERATION = 1200.0F;
		static constexpr float DECELERATION = 1600.0F;
		static constexpr ModwinVec2 COLLISION_OFFSET = { 20.0F, 40.0F };
		static constexpr ModwinVec2 COLLISION_SIZE = { 24.0F, 24.0F };
		static constexpr float MAXIMUM_SPEED = 180.0F;
		static constexpr uint32_t FLIP_MODE = MODWIN_FLIP_NONE;
		static constexpr ModwinVec2 SPRITE_SIZE = { 64.0F, 64.0F };
		static constexpr uint32_t STRUCT_SIZE = sizeof(ModwinEntityCreateInfo);
		static constexpr uint32_t ENTITY_FLAG = MODWIN_ENTITY_HAS_KINEMATIC_BODY;
	};

	class PlayerSprite : public Sprite
	{
		public:
			PlayerSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def, const SavedEntityState& state,
				std::size_t index);

			void SetInput(float movementX, float movementY, bool attackPressed);

			void Update(float deltaSeconds, const ModwinEngineApi& engine) override;

			void EquipWeapon(const Weapon weapon) { m_Weapon = weapon; }

			void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const override;

			void CancelAttack(const ModwinEngineApi& engine)
			{
				m_Weapon.Cancel(engine, GetHandle());
			}

			[[nodiscard]] bool HasActiveHitbox() const { return m_Weapon.IsActiveFrame(); }

			[[nodiscard]] bool GetAttackHitbox(const ModwinRect& playerBounds, ModwinRect& outHitbox) const noexcept
			{
				return m_Weapon.GetHitbox(playerBounds, outHitbox);
			}

			bool RegisterAttackHit(const ModwinEngineApi& engine) noexcept
			{
				return m_Weapon.RegisterHit(engine);
			}

			[[nodiscard]] bool ConsumePendingProjectile(ProjectileSpawnInfo& outSpawnInfo) noexcept
			{
				return m_Weapon.ConsumePendingProjectile(outSpawnInfo);
			}

			[[nodiscard]] int GetAttackDamage() const noexcept { return m_Weapon.GetDamage(); }

		private:
			static constexpr uint32_t kWalkFrameCount = 9U;
			static constexpr uint32_t kWalkFrameDurationMs = 80U;
			static constexpr uint32_t kIdleFrameDurationMs = 250U;
			static constexpr int kStepFrameA = 1;
			static constexpr int kStepFrameB = 5;
			static constexpr float kMinStepSfxInterval = 0.28F;

			float m_WalkAnimElapsed = 0.0F;
			int m_LastWalkFrame = -1;
			uint32_t m_LastWalkRow = 2U;
			float m_WalkSfxCooldown = 0.0F;
			std::string m_WalkSfxId;

			bool m_AttackPressed = false;
			float m_MovementX = 0.0F;
			float m_MovementY = 0.0F;
			float m_FacingX = 0.0F;
			float m_FacingY = 1.0F;
			Weapon m_Weapon;
			Vector2D m_SpawnPoint;
			int m_Health = 100;
	};
}
#endif //MODWIN_ENGINE_ENTITYSPRITE_H
