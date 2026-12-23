#ifndef MODWIN_ENGINE_MAPENTITYDEFINITION_H
#define MODWIN_ENGINE_MAPENTITYDEFINITION_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include "modwin/abi/ModwinGameApi.h"

namespace Modwin
{
	using PropertyBag = std::unordered_map<std::string, std::string>;

	struct MapEntityDefinition
	{
		uint32_t mapObjectId{};
		std::string archetype;
		std::string name;
		ModwinVec2 authoredPosition{};
		ModwinVec2 size{};
		PropertyBag properties;
	};
}

#endif //MODWIN_ENGINE_MAPENTITYDEFINITION_H
