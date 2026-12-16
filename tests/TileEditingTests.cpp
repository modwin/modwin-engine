#include "Log.h"
#include "core/ResourcePaths.h"
#include "editor/EditorCamera.h"
#include "graphics/MapParser.h"
#include "graphics/MapSerializer.h"
#include "graphics/TileCoordinate.h"

#include <filesystem>
#include <iostream>
#include <string>

namespace ModwinTests
{
	bool Check(const bool condition, const std::string& message)
	{
		if (!condition)
		{
			std::cerr << "FAILED: " << message << '\n';
		}
		return condition;
	}

	constexpr bool contains(std::string_view str, std::string_view substr) noexcept {
		return str.find(substr) != std::string_view::npos;
	}

	bool MapsAreEqual(const Modwin::TileMap& left, const Modwin::TileMap& right)
	{
		if (left.GetWidth() != right.GetWidth() ||
			left.GetHeight() != right.GetHeight() ||
			left.GetTileWidth() != right.GetTileWidth() ||
			left.GetTileHeight() != right.GetTileHeight())
		{
			return false;
		}

		const auto& leftTilesets = left.GetTilesets();
		const auto& rightTilesets = right.GetTilesets();
		if (leftTilesets.size() != rightTilesets.size())
		{
			return false;
		}

		for (std::size_t index = 0; index < leftTilesets.size(); ++index)
		{
			const auto& a = leftTilesets[index];
			const auto& b = rightTilesets[index];
			if (a.firstId != b.firstId || a.lastId != b.lastId ||
				a.tileCount != b.tileCount || a.columnCount != b.columnCount ||
				a.rowCount != b.rowCount || a.tileWidth != b.tileWidth ||
				a.tileHeight != b.tileHeight || a.name != b.name || a.source != b.source)
			{
				return false;
			}
		}

		const auto& leftLayers = left.GetLayers();
		const auto& rightLayers = right.GetLayers();
		if (leftLayers.size() != rightLayers.size())
		{
			return false;
		}

		for (std::size_t index = 0; index < leftLayers.size(); ++index)
		{
			const auto& a = leftLayers[index];
			const auto& b = rightLayers[index];
			if (a.GetName() != b.GetName() || a.GetWidth() != b.GetWidth() ||
				a.GetHeight() != b.GetHeight() || a.GetTiles() != b.GetTiles())
			{
				return false;
			}
		}

		return true;
	}
}

int main(const int argc, char** argv)
{
	if (argc != 3)
	{
		std::cerr << "Expected a source map and test-output directory.\n";
		return 1;
	}

	Modwin::Log::Init();
	bool passed = true;

	const Modwin::MapViewport viewport{100.0F, 50.0F, 640.0F, 480.0F};
	const auto coordinate = Modwin::ScreenToTile(
		165.0F, 179.0F, viewport, 0.0F, 0.0F, 1.0F, 32, 32, 60, 34);
	passed &= ModwinTests::Check(
		coordinate == Modwin::TileCoordinate{2, 4},
		"Screen coordinates should convert to tile column 2, row 4.");
	passed &= ModwinTests::Check(
		!Modwin::ScreenToTile(99.0F, 50.0F, viewport, 0.0F, 0.0F, 1.0F, 32, 32, 60, 34)
			.has_value(),
		"Coordinates outside the viewport should be rejected.");
	const auto transformedCoordinate = Modwin::ScreenToTile(
		165.0F, 115.0F, viewport, 64.0F, 64.0F, 2.0F, 32, 32, 60, 34);
	passed &= ModwinTests::Check(
		transformedCoordinate == Modwin::TileCoordinate{3, 3},
		"Mouse conversion should account for camera position and zoom.");

	Modwin::Camera2D camera = {{9999.0F, 9999.0F}, 8.0F};
	camera.ClampToMap(viewport, 1920.0F, 1088.0F);
	passed &= ModwinTests::Check(camera.zoom == 4.0F, "Camera zoom should be clamped to its supported maximum.");
	passed &= ModwinTests::Check(
		camera.position.X == 1760.0F && camera.position.Y == 968.0F,
		"Camera position should remain within the visible map bounds.");

	const std::filesystem::path sourceMap = argv[1];
	const Modwin::ProjectContext context = Modwin::CreateProjectContext(sourceMap);
	passed &= ModwinTests::Check(
		context.activeMapPath == std::filesystem::absolute(sourceMap).lexically_normal(),
		"An explicit project context should retain the selected map path.");
	passed &= ModwinTests::Check(
		context.assetRoot == context.activeMapPath.parent_path().parent_path(),
		"The asset root should be inferred from the selected map directory.");

	auto original = Modwin::MapParser::LoadFromFile(sourceMap);
	passed &= ModwinTests::Check(original.has_value(), "The source TMX map should parse.");
	if (!original.has_value())
	{
		return 1;
	}
	auto metaData = original->GetMapMetaData();
	passed &= ModwinTests::Check(metaData.music.has_value(), "The map should TMX map should have music path");

	passed &= ModwinTests::Check(ModwinTests::contains(metaData.music.value().string(), "resources/audio/tracks/") , "The map should contain a valid music path."); // contains("../audio/tracks/"
	auto& layers = original->GetLayers();
	passed &= ModwinTests::Check(!layers.empty(), "The source map should contain layers.");
	if (layers.empty())
	{
		return 1;
	}

	const Modwin::TileGid oldTile = layers.front().GetTile(0, 0);
	const Modwin::TileGid replacement = oldTile == 1U ? 2U : 1U;
	passed &= ModwinTests::Check(layers.front().SetTile(0, 0, replacement), "A tile should be editable.");
	passed &= ModwinTests::Check(
		!layers.front().SetTile(0, 0, replacement),
		"Writing the existing value should not report a change.");

	const std::filesystem::path outputDirectory = argv[2];
	std::filesystem::create_directories(outputDirectory);
	const std::filesystem::path savedMap = outputDirectory / "map-round-trip.tmx";
	passed &= ModwinTests::Check(
		Modwin::MapSerializer::Save(*original, savedMap),
		"The modified map should save.");

	auto reloaded = Modwin::MapParser::LoadFromFile(savedMap);
	passed &= ModwinTests::Check(reloaded.has_value(), "The saved map should reload.");
	if (reloaded.has_value())
	{
		passed &= ModwinTests::Check(
			ModwinTests::MapsAreEqual(*original, *reloaded),
			"The saved and reloaded maps should contain equivalent data.");
	}

	std::error_code cleanupError;
	std::filesystem::remove(savedMap, cleanupError);
	return passed ? 0 : 1;
}
