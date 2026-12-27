#pragma once

#include "physics/Vector2D.h"

#include <cstdint>
#include <string>
#include <unordered_map>

namespace Modwin
{
	struct MapObject
	{
		std::uint32_t id = 0;
		std::string name;
		std::string type;
		Vector2D position{};
		Vector2D size{};
		std::unordered_map<std::string, std::string> properties;
	};
}