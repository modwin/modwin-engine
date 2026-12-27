#include "game/NpcBrain.h"

#include <cmath>

namespace Modwin
{
	namespace
	{
		constexpr float kEpsilon = 1e-4F;
		constexpr float kTwoPi = 6.2831853F;
		constexpr float kPatrolAngularSpeed = 1.2F;
		constexpr float kPatrolMoveScale = 0.6F;
		constexpr float kAttackExitHysteresis = 1.2F;

		ModwinVec2 DirectionTo(ModwinVec2 from, ModwinVec2 to, float scale = 1.0F) noexcept
		{
			const float dx = to.x - from.x;
			const float dy = to.y - from.y;
			const float lenSq = dx * dx + dy * dy;
			if (!std::isfinite(lenSq) || lenSq <= kEpsilon * kEpsilon)
			{
				return { 0.0F, 0.0F };
			}
			const float invLen = scale / std::sqrt(lenSq);
			const float outX = dx * invLen;
			const float outY = dy * invLen;
			if (!std::isfinite(outX) || !std::isfinite(outY))
			{
				return { 0.0F, 0.0F };
			}
			return { outX, outY };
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
		switch (currentState)
		{
		case NpcState::Idle:
		{
			if (CanAggro(obs, config))
			{
				return { NpcState::Chase, DirectionTo(obs.selfPosition, obs.targetPosition), false, false };
			}
			if (obs.timeInState >= config.idleDuration)
			{
				return { NpcState::Patrol, { 0.0F, 0.0F }, false, false };
			}
			return { NpcState::Idle, { 0.0F, 0.0F }, false, false };
		}
		case NpcState::Patrol:
		{
			if (CanAggro(obs, config))
			{
				return { NpcState::Chase, DirectionTo(obs.selfPosition, obs.targetPosition), false, false };
			}
			if (obs.distanceFromHome > config.patrolRadius)
			{
				return {
					NpcState::Patrol,
					DirectionTo(obs.selfPosition, obs.homePosition, kPatrolMoveScale),
					false,
					false
				};
			}
			m_PatrolAngle = std::fmod(m_PatrolAngle + obs.deltaSeconds * kPatrolAngularSpeed, kTwoPi);
			const ModwinVec2 waypoint{
				obs.homePosition.x + std::cos(m_PatrolAngle) * config.patrolRadius,
				obs.homePosition.y + std::sin(m_PatrolAngle) * config.patrolRadius
			};
			return {
				NpcState::Patrol,
				DirectionTo(obs.selfPosition, waypoint, kPatrolMoveScale),
				false,
				false
			};
		}
		case NpcState::Chase:
		{
			if (config.faction != Faction::Hostile ||
			    !obs.hasTarget ||
			    obs.distanceFromHome > config.leashRadius)
			{
				return {
					NpcState::Patrol,
					DirectionTo(obs.selfPosition, obs.homePosition, kPatrolMoveScale),
					false,
					false
				};
			}
			if (obs.distanceToTarget <= config.attackRadius)
			{
				return { NpcState::Attack, { 0.0F, 0.0F }, false, false };
			}
			return { NpcState::Chase, DirectionTo(obs.selfPosition, obs.targetPosition), false, false };
		}
		case NpcState::Attack:
		{
			if (config.faction != Faction::Hostile ||
			    !obs.hasTarget ||
			    obs.distanceFromHome > config.leashRadius)
			{
				return { NpcState::Patrol, { 0.0F, 0.0F }, false, false };
			}
			if (obs.distanceToTarget > config.attackRadius * kAttackExitHysteresis)
			{
				return { NpcState::Chase, DirectionTo(obs.selfPosition, obs.targetPosition), false, false };
			}
			const bool canAttack = obs.attackCooldownRemaining <= 0.0F;
			return { NpcState::Attack, { 0.0F, 0.0F }, canAttack, canAttack };
		}
		case NpcState::Dead:
		{
			break;
		}
		}
		return { NpcState::Dead, { 0.0F, 0.0F }, false, false };
	}

	void SimpleFsmBrain::Reset()
	{
		m_PatrolAngle = 0.0F;
	}
}
