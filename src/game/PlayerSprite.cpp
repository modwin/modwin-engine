#include "game/PlayerSprite.h"

#include <cmath>

namespace
{
	ModwinEntityCommand MakeKinematicCommand(ModwinEntityHandle entity, float x, float y) noexcept
	{
		ModwinEntityCommand cmd{};
		cmd.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		cmd.type = MODWIN_COMMAND_SET_KINEMATIC_INPUT;
		cmd.entity = entity;
		cmd.value0 = x;
		cmd.value1 = y;
		return cmd;
	}

	ModwinEntityCommand MakeAnimationCommand(
		ModwinEntityHandle entity, uint32_t row, uint32_t frames, uint32_t durationMs) noexcept
	{
		ModwinEntityCommand cmd{};
		cmd.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		cmd.type = MODWIN_COMMAND_SET_ANIMATION;
		cmd.entity = entity;
		cmd.data0 = row;
		cmd.data1 = frames;
		cmd.data2 = durationMs;
		return cmd;
	}
}

namespace Modwin
{
	PlayerSprite::PlayerSprite(const ModwinEngineApi& engine, const SavedEntityState& state,
		size_t index) : Sprite(SpriteType::Player, index),
		                m_Weapon(Weapon(StringToWeaponType(state.weaponType))),
		                m_SpawnPoint(state.position.x, state.position.y)
	{
		constexpr PlayerSpecs specs;
		ModwinEntityCreateInfo info;
		info.position = state.position;
		info.texture_id = state.textureId.c_str();
		info.struct_size = specs.STRUCT_SIZE;
		info.acceleration = specs.ACCELERATION;
		info.deceleration = specs.DECELERATION;
		info.collision_offset = specs.COLLISION_OFFSET;
		info.collision_size = specs.COLLISION_SIZE;
		info.maximum_speed = specs.MAXIMUM_SPEED;
		info.flags = specs.ENTITY_FLAG;
		info.sprite_size = specs.SPRITE_SIZE;
		info.flip_mode = specs.FLIP_MODE;

		const auto handle = engine.create_entity(engine.engine_context, &info);
		engine.set_camera_target(engine.engine_context, handle);
		SetHandle(handle);
	}

	void PlayerSprite::SetInput(float movementX, float movementY, bool attackPressed)
	{
		m_AttackPressed = attackPressed || m_AttackPressed;
		if (!m_AttackPressed)
		{
			m_MovementX = movementX;
			m_MovementY = movementY;
		}
	}

	void PlayerSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
		m_Weapon.Update(deltaSeconds, engine, GetHandle());
		if (!m_Weapon.IsAttacking())
		{
			const float inputLengthSquared =
					m_MovementX * m_MovementX +
					m_MovementY * m_MovementY;
			if (inputLengthSquared > 0.0F)
			{
				const float inverseLength = 1.0F / std::sqrt(inputLengthSquared);
				m_FacingX = m_MovementX * inverseLength;
				m_FacingY = m_MovementY * inverseLength;
			}
			const bool moving = inputLengthSquared > 0.0F;
			const bool horizontal = std::abs(m_FacingX) > std::abs(m_FacingY);
			uint32_t facingRow = 2U;
			if (horizontal)
			{
				facingRow = m_FacingX > 0.0F ? 3U : 1U;
			}
			else if (m_FacingY < 0.0F)
			{
				facingRow = 0U;
			}
			if (m_AttackPressed)
			{
				ModwinVec2 pos;
				engine.get_entity_position(engine.engine_context,GetHandle(), &pos);
				m_Weapon.TryAttack(engine, GetHandle(), pos, facingRow);
				m_AttackPressed = false;
			}
		}
	}

	void PlayerSprite::SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const
	{
		Sprite::SaveState(engine, outState);
		outState.weaponType = WeaponTypeToString(m_Weapon.GetType());
	}
}
