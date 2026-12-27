#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstdint>
#include <string>

namespace Modwin
{
	struct SavedEntityState
	{
		std::uint32_t mapObjectId = 0;
		ModwinVec2 position{};
		int hp = 0;
		bool alive = true;
		bool activated = false;
		std::string equippedWeapon;
	};
}