#ifndef MODWIN_ENGINE_MAPMETADATA_H
#define MODWIN_ENGINE_MAPMETADATA_H
#include <filesystem>
#include <string>
#include <unordered_map>
#include <optional>
#include <sstream>

#include "physics/Vector2D.h"

namespace Modwin
{
	struct MapMetaData // Map-specific meta data
	{
		std::optional<std::filesystem::path> music;
		std::unordered_map<std::string, std::string> properties;
	};

}
#endif //MODWIN_ENGINE_MAPMETADATA_H
