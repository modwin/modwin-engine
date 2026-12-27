#pragma once

#include "modwin/abi/ModwinGameApi.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <charconv>
#include <cstdlib>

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

	[[nodiscard]] inline int GetIntProperty(
		const MapEntityDefinition& def,
		const std::string& key,
		int fallback = 0) noexcept
	{
		const auto it = def.properties.find(key);
		if (it == def.properties.end()) return fallback;
		int value = fallback;
		const char* begin = it->second.data();
		const char* end = begin + it->second.size();
		auto [ptr, ec] = std::from_chars(begin, end, value);
		return ec == std::errc{} ? value : fallback;
	}

	[[nodiscard]] inline float GetFloatProperty(
		const MapEntityDefinition& def,
		const std::string& key,
		float fallback = 0.0F) noexcept
	{
		const auto it = def.properties.find(key);
		if (it == def.properties.end()) return fallback;
		char* endPtr = nullptr;
		const float value = std::strtof(it->second.c_str(), &endPtr);
		return (endPtr != it->second.c_str()) ? value : fallback;
	}
}
