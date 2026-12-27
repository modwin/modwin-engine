#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstdint>

namespace Modwin
{

	enum class NpcState : std::uint8_t
	{
		Idle,
		Patrol,
		Chase,
		Attack,
		Dead
	};

	enum class Faction : std::uint8_t
	{
		Friendly,
		Hostile
	};

	struct NpcConfig
	{
		Faction faction = Faction::Hostile;
		float aggroRadius = 180.0F;
		float leashRadius = 320.0F;
		float attackRadius = 36.0F;
		float patrolRadius = 96.0F;
		float idleDuration = 1.5F;
		float attackCooldown = 0.8F;
	};

	struct NpcObservation
	{
		ModwinVec2 selfPosition{};
		ModwinVec2 homePosition{};
		ModwinVec2 targetPosition{};
		bool hasTarget = false;
		float distanceToTarget = 0.0F;
		float distanceFromHome = 0.0F;
		float hpRatio = 1.0F;
		float timeInState = 0.0F;
		float attackCooldownRemaining = 0.0F;
		float deltaSeconds = 0.0F;
	};

	struct NpcIntent
	{
		NpcState nextState = NpcState::Idle;
		ModwinVec2 moveDirection{};
		bool wantAttack = false;
		bool wantPlayPrimarySfx = false;
	};

	class INpcBrain
	{
		public:
			INpcBrain() = default;

			virtual ~INpcBrain() = default;

			[[nodiscard]] virtual NpcIntent Decide(const NpcObservation& obs, NpcState currentState,
				const NpcConfig& config) = 0;

			virtual void Update(float deltaTime, ModwinVec2 position) = 0;

		private:
			NpcState m_State = NpcState::Patrol;
	};

	class SimpleFsmBrain final : public INpcBrain
	{
		public:
			[[nodiscard]] NpcIntent Decide(
				const NpcObservation& obs,
				NpcState currentState,
				const NpcConfig& config) override;

			void Update(float deltaTime, ModwinVec2 position) override;

		private:
			float m_PatrolAngle = 0.0F;
	};
}
