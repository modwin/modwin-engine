#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstdint>

namespace Modwin
{
	struct Vector2D;

	enum class NpcState : std::uint8_t
	{
		Idle,
		Patrol,
		Chase,
		Attack,
		Dead
	};

	enum class Faction : std::uint8_t
	{
		Friendly,
		Hostile
	};

	class NpcBrain
	{
		public:
			NpcBrain();

			void Update(float deltaTime, Vector2D position);

		private:
			NpcState m_State = NpcState::Patrol;
	};
}
