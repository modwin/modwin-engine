#pragma once
#ifndef MODWIN_ENGINE_MAPOBJECT_H
#define MODWIN_ENGINE_MAPOBJECT_H
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

#include "physics/Vector2D.h"

namespace Modwin
{
	struct MapObject // Map specific objects for each level.
{
		uint8_t id;
		std::string name; // Entity specific name Door_1/Player spawn etc.
		std::string type; // Entity type etc.
		std::optional<std::filesystem::path> path; // Path to resource, texture, script etc.
		Vector2D position; // X and Y pos pixel coordinates on map
		Vector2D size;
		std::unordered_map<std::string, std::string> properties;
};
}
#endif //MODWIN_ENGINE_MAPOBJECT_H
