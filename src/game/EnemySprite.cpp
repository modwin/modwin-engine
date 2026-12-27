#include "game/EnemySprite.h"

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
		  m_PrimarySfxId(GetProperty(def, "sfx"))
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
		if (textureId.empty())
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "EnemySprite missing 'texture' property: " + def.name;
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			return;
		}

		ModwinEntityCreateInfo info{};
		info.struct_size = EnemySpecs::STRUCT_SIZE;
		info.flags = EnemySpecs::ENTITY_FLAG;
		info.position = state.position;
		info.sprite_size = (def.size.x > 0.0F && def.size.y > 0.0F) ? def.size : EnemySpecs::SPRITE_SIZE;
		info.maximum_speed = GetFloatProperty(def, "speed", EnemySpecs::MAXIMUM_SPEED);
		info.acceleration = EnemySpecs::ACCELERATION;
		info.deceleration = EnemySpecs::DECELERATION;
		info.flip_mode = EnemySpecs::FLIP_MODE;
		info.texture_id = textureId.c_str();
		info.collision_offset = EnemySpecs::COLLISION_OFFSET;
		info.collision_size = EnemySpecs::COLLISION_SIZE;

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

		m_AttackCooldownRemaining = std::max(0.0F, m_AttackCooldownRemaining - deltaSeconds);

		ModwinVec2 selfPos{};
		if (engine.get_entity_position(engine.engine_context, handle, &selfPos) != MODWIN_RESULT_OK)
		{
			return;
		}

		m_TargetPosition = selfPos;
		m_HasTarget = false;
	}

	void EnemySprite::SetTarget(ModwinVec2 target, bool hasTarget) noexcept
	{
		m_TargetPosition = target;
		m_HasTarget = hasTarget;
	}
}
