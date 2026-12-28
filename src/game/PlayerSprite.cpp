#include "game/PlayerSprite.h"

#include <cmath>

#include "game/MapEntityDefinition.h"

namespace Modwin
{
	PlayerSprite::PlayerSprite(
		const ModwinEngineApi& engine,
		const MapEntityDefinition& def,
		const SavedEntityState& state,
		std::size_t index)
		: Sprite(SpriteType::Player, index),
		  m_Weapon(StringToWeaponType(
			  !state.equippedWeapon.empty()
				  ? state.equippedWeapon
				  : GetProperty(def, "weapon", "none"))),
		  m_SpawnPoint(def.authoredPosition.x, def.authoredPosition.y)
	{
		const std::string textureId = GetProperty(def, "texture", "player");

		ModwinEntityCreateInfo info{};
		info.struct_size = PlayerSpecs::STRUCT_SIZE;
		info.flags = PlayerSpecs::ENTITY_FLAG;
		info.sprite_size = PlayerSpecs::SPRITE_SIZE;
		info.acceleration = PlayerSpecs::ACCELERATION;
		info.deceleration = PlayerSpecs::DECELERATION;
		info.flip_mode = PlayerSpecs::FLIP_MODE;
		info.collision_offset = PlayerSpecs::COLLISION_OFFSET;
		info.collision_size = PlayerSpecs::COLLISION_SIZE;
		info.position = state.position;
		info.maximum_speed = GetFloatProperty(def, "speed", PlayerSpecs::MAXIMUM_SPEED);
		info.texture_id = textureId.c_str();
		m_WalkSfxId = GetProperty(def, "walk_sfx", "player_walk_1");

		const ModwinEntityHandle handle = engine.create_entity(engine.engine_context, &info);
		if (handle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "Error creating PlayerSprite: " + def.name;
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			return;
		}

		SetHandle(handle);
		if (engine.set_camera_target != nullptr)
		{
			engine.set_camera_target(engine.engine_context, handle);
		}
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

		const float inputLengthSquared =
				m_MovementX * m_MovementX +
				m_MovementY * m_MovementY;
		const bool moving = inputLengthSquared > 0.0F;

		if (!m_Weapon.IsAttacking() && moving)
		{
			const float inverseLength = 1.0F / std::sqrt(inputLengthSquared);
			m_FacingX = m_MovementX * inverseLength;
			m_FacingY = m_MovementY * inverseLength;
		}

		uint32_t facingRow = 2U;
		if (std::abs(m_FacingX) > std::abs(m_FacingY))
		{
			facingRow = m_FacingX > 0.0F ? 3U : 1U;
		}
		else if (m_FacingY < 0.0F)
		{
			facingRow = 0U;
		}

		if (!m_Weapon.IsAttacking() && m_AttackPressed && engine.get_entity_position != nullptr)
		{
			ModwinVec2 pos{};
			if (engine.get_entity_position(engine.engine_context, GetHandle(), &pos) == MODWIN_RESULT_OK)
			{
				m_Weapon.TryAttack(engine, GetHandle(), pos, facingRow);
			}
		}
		m_AttackPressed = false;

		m_WalkSfxCooldown = std::max(0.0F, m_WalkSfxCooldown - deltaSeconds);

		const bool attacking = m_Weapon.IsAttacking();
		ModwinEntityCommand commands[2] = {
			MakeKinematicCommand(
				GetHandle(),
				attacking ? 0.0F : m_MovementX,
				attacking ? 0.0F : m_MovementY),
			MakeAnimationCommand(
				GetHandle(),
				facingRow,
				moving ? kWalkFrameCount : 1U,
				moving ? kWalkFrameDurationMs : kIdleFrameDurationMs)
		};

		engine.submit_entity_commands(
			engine.engine_context,
			commands,
			attacking ? 1U : 2U);

		if (attacking || !moving)
		{
			m_WalkAnimElapsed = 0.0F;
			m_LastWalkFrame = -1;
			return;
		}

		if (facingRow != m_LastWalkRow)
		{
			m_WalkAnimElapsed = 0.0F;
			m_LastWalkFrame = -1;
			m_LastWalkRow = facingRow;
		}

		constexpr float kFrameDurationSec = static_cast<float>(kWalkFrameDurationMs) / 1000.0F;
		constexpr float kCycleDurationSec = static_cast<float>(kWalkFrameCount) * kFrameDurationSec;

		m_WalkAnimElapsed = std::fmod(m_WalkAnimElapsed + deltaSeconds, kCycleDurationSec);
		const int walkFrame = static_cast<int>(m_WalkAnimElapsed / kFrameDurationSec) %
			static_cast<int>(kWalkFrameCount);

		if (walkFrame != m_LastWalkFrame)
		{
			m_LastWalkFrame = walkFrame;
			const bool isFootstepFrame = (walkFrame == kStepFrameA || walkFrame == kStepFrameB);
			if (isFootstepFrame &&
				m_WalkSfxCooldown <= 0.0F &&
				!m_WalkSfxId.empty() &&
				engine.play_sfx != nullptr)
			{
				engine.play_sfx(engine.engine_context, m_WalkSfxId.c_str(), 1.0F);
				m_WalkSfxCooldown = kMinStepSfxInterval;
			}
		}
	}

	void PlayerSprite::SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const
	{
		Sprite::SaveState(engine, outState);
		outState.equippedWeapon = std::string(WeaponTypeToString(m_Weapon.GetType()));
	}
}
