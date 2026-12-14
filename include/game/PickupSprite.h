#ifndef MODWIN_ENGINE_WEAPONSPRITE_H
#define MODWIN_ENGINE_WEAPONSPRITE_H
#include "Sprite.h"

namespace Modwin
{
	enum class WeaponType
	{
		Sword, Bow, None

	};

	class WeaponSprite: public Sprite
	{
		public:

		private:
			Vector2D m_SpawnPoint;


	};
}
#endif //MODWIN_ENGINE_WEAPONSPRITE_H
