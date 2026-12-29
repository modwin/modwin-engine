#include "game/EnemySprite.h"

#include <algorithm>
#include <cmath>

namespace Modwin
{
	namespace
	{
		float Distance(ModwinVec2 a, ModwinVec2 b) noexcept
		{
			const float dx = b.x - a.x;
			const float dy = b.y - a.y;
			return std::sqrt(dx * dx + dy * dy);
		}

		std::uint32_t DirectionToRow(ModwinVec2 dir, std::uint32_t fallbackRow) noexcept
		{
			if (dir.x * dir.x + dir.y * dir.y <= 1e-6F)
			{
				return fallbackRow;
			}
			if (std::abs(dir.x) > std::abs(dir.y))
			{
				return dir.x > 0.0F ? 3U : 1U;
			}
			return dir.y < 0.0F ? 0U : 2U;
		}
	}

	EnemySprite::EnemySprite(
		const ModwinEngineApi& engine,
		const MapEntityDefinition& def,
		const SavedEntityState& state,
		std::size_t index,
		std::unique_ptr<INpcBrain> brain)
		: Sprite(SpriteType::Enemy, index),
		  m_Brain(brain != nullptr ? std::move(brain) : std::make_unique<SimpleFsmBrain>()),
		  m_HomePosition(def.authoredPosition),
		  m_Hp(state.hp),
		  m_MaxHp(std::max(1, GetIntProperty(def, "hp", state.hp))),
		  m_PrimarySfxId(GetProperty(def, "sfx")),
		  m_HitSfxId(GetProperty(def, "hit_sfx")),
		  m_MoveFrameCount(std::max(1, GetIntProperty(def, "anim_frames", 3))),
		  m_MoveFrameMs(std::max(1, GetIntProperty(def, "anim_ms", 120)))
	{
		const std::string factionProp = GetProperty(def, "faction");
		if (factionProp == "friendly")
		{
			m_Config.faction = Faction::Friendly;
		}
		m_Config.aggroRadius = GetFloatProperty(def, "aggro_radius", m_Config.aggroRadius);
		m_Config.leashRadius = GetFloatProperty(def, "leash_radius", m_Config.leashRadius);
		m_Config.attackRadius = GetFloatProperty(def, "attack_radius", m_Config.attackRadius);
		m_Config.patrolRadius = GetFloatProperty(def, "patrol_radius", m_Config.patrolRadius);
		m_Config.idleDuration = GetFloatProperty(def, "idle_duration", m_Config.idleDuration);
		m_Config.attackCooldown = GetFloatProperty(def, "attack_cooldown", m_Config.attackCooldown);

		const std::string textureId = GetProperty(def, "texture");
		const std::string hurtTextureId = GetProperty(def, "texture_hurt");
		if (textureId.empty())
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "EnemySprite missing 'texture' property: " + def.name;
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			return;
		}
		m_TextureId = textureId;
		m_HurtTextureId = hurtTextureId;

		ModwinEntityCreateInfo info{};
		info.struct_size = EnemySpecs::STRUCT_SIZE;
		info.flags = EnemySpecs::ENTITY_FLAG;
		info.position = state.position;
		info.sprite_size = {
			static_cast<float>(GetIntProperty(def, "sprite_size_x", EnemySpecs::SPRITE_SIZE.x)),
			static_cast<float>(GetIntProperty(def, "sprite_size_y", EnemySpecs::SPRITE_SIZE.y))
		};
		info.maximum_speed = GetFloatProperty(def, "speed", EnemySpecs::MAXIMUM_SPEED);
		info.acceleration = EnemySpecs::ACCELERATION;
		info.deceleration = EnemySpecs::DECELERATION;
		info.flip_mode = EnemySpecs::FLIP_MODE;
		info.texture_id = textureId.c_str();
		info.collision_offset = EnemySpecs::COLLISION_OFFSET;
		info.collision_size = EnemySpecs::COLLISION_SIZE;
		m_AttackDamage = GetIntProperty(def, "attack_damage", 0);


		const ModwinEntityHandle handle = engine.create_entity(engine.engine_context, &info);
		if (handle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "Error creating EnemySprite: " + def.name;
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			return;
		}

		SetHandle(handle);
	}

	void EnemySprite::SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const
	{
		Sprite::SaveState(engine, outState);
		outState.hp = m_Hp;
	}

	void EnemySprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
		const ModwinEntityHandle handle = GetHandle();
		if (handle == MODWIN_INVALID_ENTITY_HANDLE || m_Brain == nullptr ||
		    engine.get_entity_position == nullptr || engine.submit_entity_commands == nullptr)
		{
			return;
		}
		if (m_HurtFlashTimer > 0.0F)
		{
			m_HurtFlashTimer = std::max(0.0F, m_HurtFlashTimer - deltaSeconds);
			if (m_HurtFlashTimer <= 0.0F && !m_HurtTextureId.empty() && engine.set_entity_texture != nullptr)
			{
				engine.set_entity_texture(engine.engine_context, handle, m_TextureId.c_str());
			}
		}
		m_AttackCooldownRemaining = std::max(0.0F, m_AttackCooldownRemaining - deltaSeconds);

		ModwinVec2 selfPos{};
		if (engine.get_entity_position(engine.engine_context, handle, &selfPos) != MODWIN_RESULT_OK)
		{
			return;
		}

		// Build observation
		NpcObservation observation{
			selfPos, m_HomePosition, m_TargetPosition, m_HasTarget,
			m_HasTarget ? Distance(selfPos, m_TargetPosition) : 0.0F,
			Distance(selfPos, m_HomePosition),
			std::clamp(static_cast<float>(m_Hp) / static_cast<float>(m_MaxHp), 0.0F, 1.0F),
			m_TimeInState,
			m_AttackCooldownRemaining,
			deltaSeconds
		};
		// Translate obs to intention.
		const NpcIntent intent = m_Brain->Decide(observation, m_State, m_Config);
		if (intent.nextState != m_State)
		{
			m_State = intent.nextState;
			m_TimeInState = 0.0F;
		}
		else
		{
			m_TimeInState += deltaSeconds;
		}

		// Translate intention to action.
		const bool moving =
				intent.moveDirection.x * intent.moveDirection.x +
				intent.moveDirection.y * intent.moveDirection.y > 1e-6F;
		m_FacingRow = DirectionToRow(intent.moveDirection, m_FacingRow);

		const ModwinEntityCommand commands[2] = {
			MakeKinematicCommand(handle, intent.moveDirection.x, intent.moveDirection.y),
			MakeAnimationCommand(
				handle,
				m_FacingRow,
				moving ? m_MoveFrameCount : 1U,
				moving ? m_MoveFrameMs : 250U)
		};
		engine.submit_entity_commands(engine.engine_context, commands, 2U);

		if (intent.wantAttack)
		{
			m_AttackCooldownRemaining = m_Config.attackCooldown;
			// TODO: emit damage / attack hitbox when player health/OnHit is wired.
		}

		if (intent.wantPlayPrimarySfx && !m_PrimarySfxId.empty() && engine.play_sfx != nullptr)
		{
			engine.play_sfx(engine.engine_context, m_PrimarySfxId.c_str(), 1.0F);
		}
	}

	void EnemySprite::SetTarget(ModwinVec2 target, bool hasTarget) noexcept
	{
		m_TargetPosition = target;
		m_HasTarget = hasTarget;
	}

	void EnemySprite::TakeDamage(int amount, const ModwinEngineApi& engine, float /*deltaSeconds*/)
	{
		if (amount <= 0 || m_State == NpcState::Dead || IsPendingDestroy())
		{
			return;
		}
		m_Hp = std::max(0, m_Hp - amount);
		if (!m_HitSfxId.empty() && engine.play_sfx != nullptr)
		{
			engine.play_sfx(engine.engine_context, m_HitSfxId.c_str(), 1.0F);
		}

		if (!m_HurtTextureId.empty() && engine.set_entity_texture != nullptr &&
		    engine.set_entity_texture(engine.engine_context, GetHandle(), m_HurtTextureId.c_str()) == MODWIN_RESULT_OK)
		{
			m_HurtFlashTimer = EnemySpecs::HURT_FLASH_DURATION;
		}
		if (m_Hp <= 0)
		{
			m_State = NpcState::Dead;
			MarkDestroy();
		}
	}
}
