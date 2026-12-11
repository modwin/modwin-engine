#ifndef MODWIN_ENGINE_ENTITYSPRITE_H
#define MODWIN_ENGINE_ENTITYSPRITE_H
#include "Sprite.h"
#include "WeaponSprite.h"
#include "physics/Vector2D.h"

namespace Modwin
{
	class PlayerSprite: public Sprite
	{
		public:
			PlayerSprite();

			void EquipWeapon(const WeaponType weapon){m_Weapon = weapon;}

		private:
			WeaponType m_Weapon = WeaponType::None;
			Vector2D m_SpawnPoint;


	};
}
#endif //MODWIN_ENGINE_ENTITYSPRITE_H
