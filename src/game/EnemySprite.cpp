#include "game/EnemySprite.h"

namespace Modwin
{
	EnemySprite::EnemySprite(const ModwinEngineApi& engine, const SavedEntityState& state,
		size_t index) : Sprite(SpriteType::Enemy, index), m_SpawnPoint(state.position.x, state.position.y),
		                m_Hp(state.hp)
	{
		constexpr EnemySpecs specs;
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
		if (handle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			std::string msg = "Error creating EnemySprite = ";
			engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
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
	}
}
