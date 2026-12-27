#pragma once
#include "game/EnemySprite.h"

namespace Modwin
{
	enum class NPCState : uint8_t
	{
		Idle,
		Patrol,
		Chase,
		Attack,
	};

	enum class Faction : uint8_t
	{
		Friendly,
		Hostile,
	};

	class NPC
	{
		public:
			NPC();

			void Update(float deltaTime, Vector2D position);

		private:
			NPCState m_State;
	};
}
