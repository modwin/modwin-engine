#pragma once
#include <cstdint>

namespace Modwin
{
	struct Vector2D;

	enum class NPCState : std::uint8_t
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
