#ifndef MODWIN_ENGINE_ENTITYSPRITE_H
#define MODWIN_ENGINE_ENTITYSPRITE_H
#include "Sprite.h"
#include "CollectibleSprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class PlayerSprite: public Sprite
	{
		public:
			PlayerSprite(const ModwinEngineApi& engine, const SavedEntityState& state, size_t savedIndex):
			Sprite(SpriteType::Player, savedIndex),
			m_SpawnPoint(state.position.x, state.position.y){}

			void EquipWeapon(const WeaponType weapon){m_Weapon = weapon;}
			void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const override
			{
				Sprite::SaveState(engine, outState);
				outState.weaponType = WeaponTypeToString(m_Weapon);
			}

			[[nodiscard]] std::initializer_list<char> WeaponTypeToString(WeaponType weapon) const;

		private:
			WeaponType m_Weapon = WeaponType::None;
			Vector2D m_SpawnPoint;


	};
}
#endif //MODWIN_ENGINE_ENTITYSPRITE_H
