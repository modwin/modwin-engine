#ifndef MODWIN_ENGINE_ENTITYSPRITE_H
#define MODWIN_ENGINE_ENTITYSPRITE_H
#include "Sprite.h"
#include "CollectibleSprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	struct PlayerSpecs
	{
		const float ACCELERATION = 1200.0F;
		const float DECELERATION = 1600.0F;
		const ModwinVec2 COLLISION_OFFSET = { 20.0F, 40.0F };
		const ModwinVec2 COLLISION_SIZE = { 24.0F, 24.0F };
		const float MAXIMUM_SPEED = 180.0F;
		const uint32_t FLIP_MODE = MODWIN_FLIP_NONE;
		const ModwinVec2 SPRITE_SIZE = { 64.0F, 64.0F };
		const uint32_t STRUCT_SIZE = sizeof(ModwinEntityCreateInfo);
		uint32_t ENTITY_FLAG = MODWIN_ENTITY_HAS_KINEMATIC_BODY;
	};

	class PlayerSprite : public Sprite
	{
		public:
			PlayerSprite(const ModwinEngineApi& engine, const SavedEntityState& state, size_t index) : Sprite(SpriteType::Player),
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
				engine.create_entity(engine.engine_context, &info);

				const auto handle = engine.create_entity(engine.engine_context, &info);
				engine.set_camera_target(engine.engine_context, handle);
				SetHandle(handle);
			}

			virtual void Update(float deltaSeconds, const ModwinEngineApi& engine)
			{
			}

			void EquipWeapon(const WeaponType weapon) { m_Weapon = weapon; }

			void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const override
			{
				Sprite::SaveState(engine, outState);
				outState.weaponType = WeaponTypeToString(m_Weapon);
			}

			[[nodiscard]] std::string_view WeaponTypeToString(WeaponType weapon) const noexcept
			{
				switch (weapon)
				{
				case WeaponType::Bow: return "Bow";
				case WeaponType::Spear: return "Spear";
				case WeaponType::Sword: return "Sword";
				default: return "None";
				}
			}

		private:
			WeaponType m_Weapon = WeaponType::None;
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_ENTITYSPRITE_H
