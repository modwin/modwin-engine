#pragma once

#include <filesystem>
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>

namespace Modwin
{
	class TextureManager
	{
		public:
			static TextureManager* GetInstance();

			void SetRenderer(SDL_Renderer* renderer) noexcept { m_Renderer = renderer; }

			bool Load(const std::string& name, const std::string& directory);

			void Destroy(const std::string& id);

			void Clean();

			bool LoadFromFile(const std::string& textureId, const std::filesystem::path& path);

			[[nodiscard]] SDL_Texture* GetTexture(const std::string& id) const noexcept;

			void Draw(const std::string& textureId, float x, float y, float width, float height,
				SDL_FlipMode flipMode = SDL_FLIP_NONE, double angleDegrees = 0.0);

			void DrawFrame(const std::string& textureId, float x, float y, float width, float height,
				int spriteRow, int frame, SDL_FlipMode flipMode, double angleDegrees = 0.0);

			void DrawTile(const std::string& textureId, int tileWidth, float x, float y, int row, int frame,
				SDL_FlipMode flipMode = SDL_FLIP_NONE);

			~TextureManager() = default;

		private:
			TextureManager() = default;

			[[nodiscard]] SDL_Texture* FindTexture(const std::string& id) const;

			std::unordered_map<std::string, SDL_Texture*> m_Textures;
			SDL_Renderer* m_Renderer = nullptr;
	};
}
