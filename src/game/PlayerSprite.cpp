#include "game/PlayerSprite.h"

#include <cmath>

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
	}

	void PlayerSprite::SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const
	{
		Sprite::SaveState(engine, outState);
		outState.weaponType = WeaponTypeToString(m_Weapon.GetType());
	}
}
