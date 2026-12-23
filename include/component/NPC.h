#ifndef MODWIN_ENGINE_NPC_H
#define MODWIN_ENGINE_NPC_H
#include "game/EnemySprite.h"

namespace Modwin
{
	enum class NPCState
	{
		Idle,
		Patrol,
		Chase,
		Attack,
	};

	class NPC
	{
		public:
			NPC();

		private:
			NPCState m_State;
			EnemySprite m_Entity;
	};
}
#endif //MODWIN_ENGINE_NPC_H