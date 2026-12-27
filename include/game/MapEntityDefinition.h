#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Modwin
{
	using PropertyBag = std::unordered_map<std::string, std::string>;

	struct MapEntityDefinition
	{
		std::uint32_t mapObjectId = 0;
		std::string archetype;
		std::string name;
		ModwinVec2 authoredPosition{};
		ModwinVec2 size{};
		PropertyBag properties;
	};

	[[nodiscard]] inline std::string GetProperty(
		const MapEntityDefinition& def,
		const std::string& key,
		std::string_view fallback = {})
	{
		const auto it = def.properties.find(key);
		return it != def.properties.end() ? it->second : std::string(fallback);
	}
}
