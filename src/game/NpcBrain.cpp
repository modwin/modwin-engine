#include "game/NpcBrain.h"

#include <cmath>

namespace Modwin
{
	namespace
	{
		constexpr float kEpsilon = 1e-4F;
		constexpr float kTwoPi = 6.2831853F;
		constexpr float kPatrolAngularSpeed = 0.7F;
		constexpr float kPatrolDuration = 3.0F;

		ModwinVec2 DirectionTo(ModwinVec2 from, ModwinVec2 to)
		{
			const float dx = to.x - from.x;
			const float dy = to.y - from.y;
			const float lenSq = dx * dx + dy * dy;
			if (lenSq <= kEpsilon * kEpsilon)
			{
				return { 0.0F, 0.0F };
			}
			const float invLen = 1.0F / std::sqrt(lenSq);
			return { dx * invLen, dy * invLen };
		}

		bool CanAggro(const NpcObservation& obs, const NpcConfig& config) noexcept
		{
			return config.faction == Faction::Hostile &&
				   obs.hasTarget &&
				   obs.distanceToTarget <= config.aggroRadius &&
				   obs.distanceFromHome <= config.leashRadius;
		}
	}

	NpcIntent SimpleFsmBrain::Decide(const NpcObservation& obs, NpcState currentState, const NpcConfig& config)
	{
		if (obs.hpRatio <= 0.0F || currentState == NpcState::Dead)
		{
			return { NpcState::Dead, { 0.0F, 0.0F }, false, false };
		}

		if (config.faction == Faction::Hostile && obs.hasTarget)
		{
			const bool tooFarFromHome = obs.distanceFromHome > config.leashRadius;
			if (!tooFarFromHome)
			{
				if (obs.distanceToTarget <= config.attackRadius)
				{
					const bool canAttack = obs.attackCooldownRemaining <= 0.0F;
					return { NpcState::Attack, { 0.0F, 0.0F }, canAttack, canAttack };
				}

				if (obs.distanceToTarget <= config.aggroRadius)
				{
					return {
						NpcState::Chase,
						DirectionTo(obs.selfPosition, obs.targetPosition),
						false,
						currentState != NpcState::Chase
					};
				}
			}
		}

		if (currentState == NpcState::Chase && obs.distanceFromHome > config.patrolRadius)
		{
			return { NpcState::Patrol, DirectionTo(obs.selfPosition, obs.homePosition), false, false };
		}

		if (currentState == NpcState::Patrol)
		{
			if (obs.timeInState >= kPatrolDuration)
			{
				return { NpcState::Idle, { 0.0F, 0.0F }, false, false };
			}

			m_PatrolAngle = std::fmod(m_PatrolAngle + kPatrolAngularSpeed * obs.deltaSeconds, kTwoPi);
			const ModwinVec2 waypoint{
				obs.homePosition.x + std::cos(m_PatrolAngle) * config.patrolRadius,
				obs.homePosition.y + std::sin(m_PatrolAngle) * config.patrolRadius
			};
			return { NpcState::Patrol, DirectionTo(obs.selfPosition, waypoint), false, false };
		}

		if (obs.timeInState >= config.idleDuration)
		{
			return { NpcState::Patrol, { 0.0F, 0.0F }, false, false };
		}

		return { NpcState::Idle, { 0.0F, 0.0F }, false, false };
	}

	void SimpleFsmBrain::Reset()
	{
		INpcBrain::Reset();
	}
}
