#ifndef MODWIN_ENGINE_NPC_H
#define MODWIN_ENGINE_NPC_H
#include "game/EnemySprite.h"

namespace Modwin
{
	class NPC
	{
		public:
			NPC();

		private:
			EnemySprite m_Entity;
	};
}
#endif //MODWIN_ENGINE_NPC_H