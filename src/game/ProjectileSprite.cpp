#include "game/ProjectileSprite.h"

#include <cmath>
#include <string>

namespace Modwin
{
	namespace
	{
		constexpr float kRadiansToDegrees = 57.2957795F;

		float DirectionToAngleDegrees(ModwinVec2 dir) noexcept
		{
			return std::atan2(dir.y, dir.x) * kRadiansToDegrees;
		}
	}

	const ProjectileSpec& GetProjectileSpec(ProjectileType projectileType) noexcept
	{
		static constexpr ProjectileSpec kNone{};
		static constexpr ProjectileSpec kArrow{
			"arrow_projectile",
			"arrow_attack",
			"arrow_hit_1",
			"arrow_hit_1",
			320.0F,
			360.0F,
			{ 64.0F, 64.0F },
			{ 24.0F, 24.0F },
			{ 16.0F, 16.0F },
			1,
			80,
			2,
			ProjectileSpec::ProjectileImpact::DamageAndDestroy
		};
		static constexpr ProjectileSpec kLootDrop{};
		static constexpr ProjectileSpec kSpell{};

		switch (projectileType)
		{
		case ProjectileType::Arrow: return kArrow;
		case ProjectileType::LootDrop: return kLootDrop;
		case ProjectileType::Spell: return kSpell;
		default: return kNone;
		}
	}

	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const ProjectileSpawnInfo& spawnInfo)
		: Sprite(SpriteType::Projectile, kUnsavedIndex),
		  m_Instigator(spawnInfo.instigator),
		  m_Spec(GetProjectileSpec(spawnInfo.type)),
		  m_Position(spawnInfo.position),
		  m_ProjectileType(spawnInfo.type),
		  m_Faction(spawnInfo.faction),
		  m_Damage(spawnInfo.damageOverride >= 0 ? spawnInfo.damageOverride : m_Spec.damage)
	{
		const float lenSq =
				spawnInfo.direction.x * spawnInfo.direction.x +
				spawnInfo.direction.y * spawnInfo.direction.y;
		if (m_ProjectileType == ProjectileType::None ||
		    m_Spec.textureId == nullptr || m_Spec.textureId[0] == '\0' ||
		    engine.create_entity == nullptr ||
		    !std::isfinite(lenSq) || lenSq <= 1e-6F)
		{
			MarkDestroy();
			return;
		}

		const float invLen = 1.0F / std::sqrt(lenSq);
		m_Direction = { spawnInfo.direction.x * invLen, spawnInfo.direction.y * invLen };

		ModwinEntityCreateInfo info{};
		info.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCreateInfo));
		info.flags = MODWIN_ENTITY_HAS_KINEMATIC_BODY;
		info.position = m_Position;
		info.sprite_size = m_Spec.spriteSize;
		info.maximum_speed = m_Spec.speed;
		info.acceleration = m_Spec.speed * 100.0F;
		info.deceleration = 0.0F;
		info.flip_mode = MODWIN_FLIP_NONE;
		info.texture_id = m_Spec.textureId;
		info.collision_offset = m_Spec.collisionOffset;
		info.collision_size = m_Spec.collisionSize;

		const ModwinEntityHandle handle = engine.create_entity(engine.engine_context, &info);
		if (handle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "Error creating ProjectileSprite.";
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			MarkDestroy();
			return;
		}

		SetHandle(handle);

		if (engine.submit_entity_commands != nullptr)
		{
			const float angleDegrees = DirectionToAngleDegrees(m_Direction);
			const ModwinEntityCommand commands[2] = {
				MakeKinematicCommand(handle, m_Direction.x, m_Direction.y),
				MakeRotationCommand(handle, angleDegrees)
			};
			engine.submit_entity_commands(engine.engine_context, commands, 2U);
		}

		if (engine.play_sfx != nullptr && m_Spec.spawnSfxId != nullptr && m_Spec.spawnSfxId[0] != '\0')
		{
			engine.play_sfx(engine.engine_context, m_Spec.spawnSfxId, 0.8F);
		}
	}

	void ProjectileSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
		const ModwinEntityHandle handle = GetHandle();
		if (handle == MODWIN_INVALID_ENTITY_HANDLE || m_HasLanded ||
		    engine.get_entity_position == nullptr || engine.submit_entity_commands == nullptr)
		{
			return;
		}

		ModwinVec2 currentPos{};
		if (engine.get_entity_position(engine.engine_context, handle, &currentPos) != MODWIN_RESULT_OK)
		{
			MarkDestroy();
			return;
		}

		if (m_HasPreviousPosition)
		{
			const float dx = currentPos.x - m_Position.x;
			const float dy = currentPos.y - m_Position.y;
			const float stepDistance = std::sqrt(dx * dx + dy * dy);
			m_DistanceTraveled += stepDistance;

			const float expectedStep = m_Spec.speed * deltaSeconds;
			if (expectedStep > 0.0F && stepDistance < expectedStep * 0.1F)
			{
				if (engine.play_sfx != nullptr && m_Spec.hitWorldSfxId != nullptr && m_Spec.hitWorldSfxId[0] != '\0')
				{
					engine.play_sfx(engine.engine_context, m_Spec.hitWorldSfxId, 0.7F);
				}
				m_HasLanded = true;
				MarkDestroy();
				return;
			}
		}

		m_Position = currentPos;
		m_HasPreviousPosition = true;

		if (m_DistanceTraveled >= m_Spec.maxDistance)
		{
			m_HasLanded = true;
			MarkDestroy();
			return;
		}

		const ModwinEntityCommand moveCommand = MakeKinematicCommand(handle, m_Direction.x, m_Direction.y);
		engine.submit_entity_commands(engine.engine_context, &moveCommand, 1U);
	}

	void ProjectileSprite::OnHitEntity(const ModwinEngineApi& engine) noexcept
	{
		if (m_HasLanded || IsPendingDestroy())
		{
			return;
		}

		if (engine.play_sfx != nullptr && m_Spec.hitEntitySfxId != nullptr && m_Spec.hitEntitySfxId[0] != '\0')
		{
			engine.play_sfx(engine.engine_context, m_Spec.hitEntitySfxId, 0.8F);
		}

		if (m_Spec.impact == ProjectileSpec::ProjectileImpact::DamageAndDestroy ||
		    m_Spec.impact == ProjectileSpec::ProjectileImpact::StickThenExpire)
		{
			m_HasLanded = true;
			MarkDestroy();
		}
	}
}
