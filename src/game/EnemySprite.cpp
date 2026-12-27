#include "game/EnemySprite.h"

namespace Modwin
{
	namespace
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
		};
	}

	EnemySprite::EnemySprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index) : Sprite(SpriteType::Enemy, index), m_Hp(state.hp),
		                                                    m_SpawnPoint(def.authoredPosition.x, def.authoredPosition.y)
	{
		constexpr EnemySpecs specs;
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
		// Increment attack cooldown.
		m_AttackCooldownRemaining = std::max(0.0F, m_AttackCooldownRemaining - deltaSeconds);

		// Get entity position.
		ModwinVec2 entityPos{};
		engine.get_entity_position(engine.engine_context, GetHandle(), &entityPos);
		// Build Npc observation.
		NpcObservation obs{ entityPos, { m_SpawnPoint.X, m_SpawnPoint.Y }, {} };
		if (m_Intent.nextState != m_State)
		{
			m_State = m_Intent.nextState;
			m_TimeInState = 0.0F;
		}
		else
		{
			m_TimeInState += deltaSeconds;
		}
	}

	void EnemySprite::SetTarget(const ModwinVec2& target, bool hasTarget)
	{
	}
}
