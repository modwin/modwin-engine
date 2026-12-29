#include "core/Engine.h"

#include "util/Log.h"
#include "graphics/MapDocument.h"
#include "graphics/MapParser.h"
#include "graphics/TextureManager.h"
#include "input/InputHandler.h"
#include "camera/Camera2D.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <iterator>

namespace
{
	ModwinResult CopyStringToBuffer(std::string_view source, char* destination, uint32_t capacity) noexcept
	{
		if (destination == nullptr || capacity == 0U)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		if (source.size() >= capacity)
		{
			destination[0] = '\0';
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		if (!source.empty())
		{
			std::memcpy(destination, source.data(), source.size());
		}

		destination[source.size()] = '\0';
		return MODWIN_RESULT_OK;
	}
}

namespace Modwin
{
	SDL_Renderer* Engine::GetRenderer() const noexcept
	{
		return m_Renderer;
	}

	bool Engine::IsRunning() const noexcept
	{
		return m_IsRunning;
	}

	bool Engine::Init(
		ModwinGameApi gameApi,
		ProjectContext projectContext)
	{
		Log::Init();
		if (!ValidateGameApi(gameApi))
		{
			return false;
		}
		m_GameApi = gameApi;
		BuildEngineApi();
		m_ProjectContext = projectContext.activeMapPath.empty()
			                   ? CreateDefaultProjectContext()
			                   : std::move(projectContext);

		if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
		{
			Log::GetCoreLogger()->error("Failed to initialize SDL: {}", SDL_GetError());
			return false;
		}

		m_Window = SDL_CreateWindow("Modwin Engine", 1920, 1080, SDL_WINDOW_RESIZABLE);
		if (m_Window == nullptr)
		{
			Log::GetCoreLogger()->error("Failed to create the window: {}", SDL_GetError());
			return false;
		}

		m_Renderer = SDL_CreateRenderer(m_Window, nullptr);
		if (m_Renderer == nullptr)
		{
			Log::GetCoreLogger()->error("Failed to create the renderer: {}", SDL_GetError());
			SDL_DestroyWindow(m_Window);
			m_Window = nullptr;
			return false;
		}
		TextureManager::GetInstance()->SetRenderer(m_Renderer);

		if (!m_AudioManager.Init())
		{
			Log::GetCoreLogger()->error("Failed to initialize AudioManager.");
		}

		if (!LoadSfx())
		{
			Log::GetCoreLogger()->error("Error sound effects.");
		}

		if (!LoadTextures())
		{
			Log::GetCoreLogger()->error("Error loading textures at path '{}'", m_ProjectContext.spritePath.string());
		}

		SDL_SetRenderVSync(m_Renderer, 1);

		if (!InitImGui())
		{
			Log::GetCoreLogger()->error("Failed to initialize ImGui.");
			TextureManager::GetInstance()->SetRenderer(nullptr);
			SDL_DestroyRenderer(m_Renderer);
			SDL_DestroyWindow(m_Window);
			m_Renderer = nullptr;
			m_Window = nullptr;
			return false;
		}

		if (!LoadProjectResources())
		{
			Log::GetCoreLogger()->error("Failed to load the initial project resources.");
			Quit();
			return false;
		}

		if (m_GameApi.initialize(m_GameApi.game_context, &m_EngineApi) != MODWIN_RESULT_OK)
		{
			Log::GetCoreLogger()->error("The game module failed to initialize.");
			Quit();
			return false;
		}
		m_GameInitialized = true;
		m_IsRunning = true;
		m_AudioManager.LoadMusic(m_ActiveDocument->map.GetMapMetaData().music.value().string());
		m_AudioManager.PlayMusic(m_ActiveDocument->map.GetMapMetaData().music.value().string());
		Log::GetCoreLogger()->info("Modwin Engine initialized successfully.");
		Log::GetCoreLogger()->info("SDL3 version = {}.", SDL_GetVersion());
		return true;
	}

	bool Engine::InitImGui()
	{
		IMGUI_CHECKVERSION();
		if (ImGui::CreateContext() == nullptr)
		{
			return false;
		}

		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

		if (!ImGui_ImplSDL3_InitForSDLRenderer(m_Window, m_Renderer))
		{
			ImGui::DestroyContext();
			return false;
		}

		if (!ImGui_ImplSDLRenderer3_Init(m_Renderer))
		{
			ImGui_ImplSDL3_Shutdown();
			ImGui::DestroyContext();
			return false;
		}

		return true;
	}

	void Engine::Run()
	{
		m_FrameClock.Reset();
		while (m_IsRunning)
		{
			m_IsRunning = ProcessEvents();
			if (!m_IsRunning)
			{
				break;
			}

			Update(m_FrameClock.Tick());
			Render();
		}
	}

	bool Engine::LoadTextures() const
	{
		if (std::filesystem::exists(m_ProjectContext.spritePath))
		{
			for (const auto& entry: std::filesystem::recursive_directory_iterator(m_ProjectContext.spritePath))
			{
				if (!entry.is_regular_file() || entry.path().extension() != ".png")
				{
					continue;
				}

				auto relPath = std::filesystem::relative(entry.path(), m_ProjectContext.spritePath);
				relPath.replace_extension("");
				const std::string textureId = entry.path().stem().string();

				if (TextureManager::GetInstance()->LoadFromFile(textureId, entry.path()))
				{
					Log::GetCoreLogger()->info("Successfully loaded texture '{}' at path: {}",
						textureId);
				}
				else
				{
					Log::GetCoreLogger()->error("Error loading texture '{}' at path '{}'",
						textureId);
				}
			}
			return true;
		}
		return false;
	}

	bool Engine::LoadSfx()
	{
		std::filesystem::path sfxPath = m_ProjectContext.soundEffectsPath;
		if (std::filesystem::exists(sfxPath))
		{
			for (const auto& file: std::filesystem::recursive_directory_iterator(sfxPath))
			{
				if (file.is_regular_file())
				{
					std::string soundId = file.path().stem().string();
					std::string fullPath = file.path().string();
					if (!m_AudioManager.LoadSfx(soundId, fullPath))
					{
						Log::GetCoreLogger()->error("Error loading sound file: {} at path: ", soundId,
							file.path().string());
					}
				}
			}
		}
		return true;
	}

	bool Engine::ProcessEvents()
	{
		auto* input = InputHandler::GetInstance();
		input->ProcessEvents();
		if (!input->ConsumeQuitRequest())
		{
			return true;
		}

		if (m_ActiveDocument.has_value() && m_ActiveDocument->IsDirty())
		{
			m_CloseConfirmationRequested = true;
			return true;
		}

		return false;
	}

	void Engine::Update(const float frameDeltaSeconds)
	{
		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		if (m_ActiveDocument.has_value())
		{
			m_MapViewport = m_EditorUI.Draw(
				m_EditorState, *m_ActiveDocument, *TextureManager::GetInstance());
			m_ActiveDocument->map.Update();
		}
		m_AudioManager.Update();
		HandlePlayModeTransition();
		if (!m_IsRunning || !m_ActiveDocument.has_value())
		{
			return;
		}

		if (m_EditorState.mode == EditorMode::Play)
		{
			UpdatePlayMode(frameDeltaSeconds);
		}
		else
		{
			UpdateEditMode(frameDeltaSeconds);
		}
	}

	void Engine::RenderEditorHighlights(float x, float y)
	{
		const auto tileWidth = static_cast<float>(m_ActiveDocument->map.GetTileWidth());
		const auto tileHeight = static_cast<float>(m_ActiveDocument->map.GetTileHeight());
		const SDL_FRect highlight{
			static_cast<float>(m_EditorState.hoveredColumn) * tileWidth - x,
			static_cast<float>(m_EditorState.hoveredRow) * tileHeight - y,
			tileWidth,
			tileHeight
		};
		SDL_SetRenderDrawColor(m_Renderer, 255, 214, 64, 255);
		SDL_RenderRect(m_Renderer, &highlight);
	}

	void Engine::UpdateEditMode(float frameDeltaSeconds)
	{
		m_EditorController.Update(m_EditorState, *m_ActiveDocument, m_MapViewport);

		const float mapWidth = m_ActiveDocument->map.GetWidth() * m_ActiveDocument->map.GetTileWidth();
		const float mapHeight = m_ActiveDocument->map.GetHeight() * m_ActiveDocument->map.GetTileHeight();
		m_EditorState.camera.ClampToMap(m_MapViewport, mapWidth, mapHeight);
	}

	void Engine::UpdatePlayMode(float frameDeltaSeconds)
	{
		m_GameApi.capture_input(m_GameApi.game_context, ImGui::GetIO().WantCaptureKeyboard ? 0U : 1U);

		m_FixedStepAccumulator = std::min(m_FixedStepAccumulator + frameDeltaSeconds, 0.2F);
		while (m_FixedStepAccumulator >= FrameClock::FixedDeltaSeconds)
		{
			m_GameApi.fixed_update(m_GameApi.game_context, FrameClock::FixedDeltaSeconds);
			m_RuntimeWorld.FixedUpdate(FrameClock::FixedDeltaSeconds, m_GameState.collisionWorld);
			m_FixedStepAccumulator -= FrameClock::FixedDeltaSeconds;
		}

		m_GameApi.update(m_GameApi.game_context, frameDeltaSeconds);
		m_RuntimeWorld.Update(frameDeltaSeconds);

		const float mapWidth = m_ActiveDocument->map.GetWidth() * m_ActiveDocument->map.GetTileWidth();
		const float mapHeight = m_ActiveDocument->map.GetHeight() * m_ActiveDocument->map.GetTileHeight();
		m_GameState.camera.Update(m_MapViewport,
			mapWidth,
			mapHeight,
			frameDeltaSeconds,
			m_RuntimeWorld);
	}

	void Engine::Render()
	{
		SDL_SetRenderDrawColor(m_Renderer, 24, 26, 32, 255);
		SDL_RenderClear(m_Renderer);

		if (m_ActiveDocument.has_value() && m_MapViewport.width > 0.0F && m_MapViewport.height > 0.0F)
		{
			const SDL_Rect viewportRect{
				static_cast<int>(m_MapViewport.x),
				static_cast<int>(m_MapViewport.y),
				static_cast<int>(m_MapViewport.width),
				static_cast<int>(m_MapViewport.height)
			};
			SDL_SetRenderViewport(m_Renderer, &viewportRect);

			const Camera2D& activeCamera = GetActiveCamera();

			SDL_SetRenderScale(m_Renderer, activeCamera.zoom, activeCamera.zoom);
			const float cameraX = std::floor(activeCamera.position.X);
			const float cameraY = std::floor(activeCamera.position.Y);

			m_ActiveDocument->map.RenderBackgroundLayers(cameraX, cameraY);

			if (m_EditorState.mode == EditorMode::Edit)
			{
				RenderEditorHighlights(activeCamera.position.X, activeCamera.position.Y);
			}
			else
			{
				m_RuntimeWorld.Render(activeCamera.position.X, activeCamera.position.Y);
			}
			m_ActiveDocument->map.RenderForeground(cameraX, cameraY);

			SDL_SetRenderScale(m_Renderer, 1.0F, 1.0F);
			SDL_SetRenderViewport(m_Renderer, nullptr);
		}

		ImGui::Render();
		ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), m_Renderer);
		SDL_RenderPresent(m_Renderer);
	}

	void Engine::Quit()
	{
		m_IsRunning = false;

		if (m_GameInitialized)
		{
			const ModwinResult result = m_GameApi.shutdown(m_GameApi.game_context);
			if (result != MODWIN_RESULT_OK)
			{
				Log::GetCoreLogger()->error(
					"The game module failed during shutdown (result {}).",
					static_cast<int>(result));
			}
			m_GameInitialized = false;
		}
		m_RuntimeWorld.Clear();
		m_GameApi = {};
		m_EngineApi = {};
		MapParser::GetInstance()->Clean();
		TextureManager::GetInstance()->Clean();
		TextureManager::GetInstance()->SetRenderer(nullptr);
		m_ActiveDocument.reset();
		m_AudioManager.Shutdown();

		if (ImGui::GetCurrentContext() != nullptr)
		{
			ImGui_ImplSDLRenderer3_Shutdown();
			ImGui_ImplSDL3_Shutdown();
			ImGui::DestroyContext();
		}

		if (m_Renderer != nullptr)
		{
			SDL_DestroyRenderer(m_Renderer);
			m_Renderer = nullptr;
		}

		if (m_Window != nullptr)
		{
			SDL_DestroyWindow(m_Window);
			m_Window = nullptr;
		}
	}

	bool Engine::LoadProjectResources()
	{
		auto tileMap = MapParser::LoadFromFile(m_ProjectContext.activeMapPath);
		if (!tileMap.has_value())
		{
			return false;
		}

		for (const auto& tileset: tileMap->GetTilesets())
		{
			const auto texturePath =
					(m_ProjectContext.activeMapPath.parent_path() / tileset.source).lexically_normal();
			if (!TextureManager::GetInstance()->LoadFromFile(tileset.name, texturePath))
			{
				return false;
			}
		}

		m_ActiveDocument.emplace(m_ProjectContext.activeMapPath, std::move(*tileMap));
		return true;
	}

	bool Engine::ValidateGameApi(const ModwinGameApi& gameApi) const
	{
		if (gameApi.abi_version != MODWIN_GAME_ABI_VERSION ||
		    gameApi.struct_size < MODWIN_GAME_API_V1_SIZE)
		{
			Log::GetCoreLogger()->error(
				"The game module uses an incompatible ABI (version {}, size {}).",
				gameApi.abi_version,
				gameApi.struct_size);
			return false;
		}

		const bool hasRequiredCallbacks =
				gameApi.initialize != nullptr &&
				gameApi.shutdown != nullptr &&
				gameApi.enter_play != nullptr &&
				gameApi.exit_play != nullptr &&
				gameApi.capture_input != nullptr &&
				gameApi.fixed_update != nullptr &&
				gameApi.update != nullptr;
		if (!hasRequiredCallbacks)
		{
			Log::GetCoreLogger()->error("The game module is missing a required callback.");
		}
		return hasRequiredCallbacks;
	}

	void Engine::BuildEngineApi() noexcept
	{
		m_EngineApi = {};
		m_EngineApi.abi_version = MODWIN_GAME_ABI_VERSION;
		m_EngineApi.struct_size = static_cast<uint32_t>(sizeof(ModwinEngineApi));
		m_EngineApi.engine_context = this;
		m_EngineApi.log = &Engine::ApiLog;
		m_EngineApi.input_key_down = &Engine::ApiInputKeyDown;
		m_EngineApi.input_key_pressed = &Engine::ApiInputKeyPressed;
		m_EngineApi.input_key_released = &Engine::ApiInputKeyReleased;
		m_EngineApi.load_texture = &Engine::ApiLoadTexture;
		m_EngineApi.create_entity = &Engine::ApiCreateEntity;
		m_EngineApi.destroy_entity = &Engine::ApiDestroyEntity;
		m_EngineApi.get_entity_position = &Engine::ApiGetEntityPosition;
		m_EngineApi.submit_entity_commands = &Engine::ApiSubmitEntityCommands;
		m_EngineApi.set_camera_target = &Engine::ApiSetCameraTarget;
		m_EngineApi.set_camera_zoom = &Engine::ApiSetCameraZoom;
		m_EngineApi.play_music = &Engine::ApiPlayMusic;
		m_EngineApi.play_sfx = &Engine::ApiPlaySFX;
		m_EngineApi.get_map_object = &Engine::ApiGetMapObject;
		m_EngineApi.get_map_object_property = &Engine::ApiGetMapObjectProperty;
		m_EngineApi.get_map_object_count = &Engine::ApiGetMapObjectCount;
		m_EngineApi.set_entity_texture = &Engine::ApiSetEntityTexture;
		m_EngineApi.get_map_object_properties = &Engine::ApiGetMapObjectProperties;
		m_EngineApi.get_entity_collision_bounds = &Engine::ApiGetEntityCollisionBounds;
		m_EngineApi.get_map_object_property_at = &Engine::ApiGetMapObjectPropertyAt;
		m_EngineApi.get_map_object_property_count = &Engine::ApiGetMapObjectPropertyCount;
		m_EngineApi.is_rect_solid = &Engine::ApiIsRectSolid;
	}

	bool Engine::HandleGameResult(const ModwinResult result, const char* operation)
	{
		if (result == MODWIN_RESULT_OK)
		{
			return true;
		}
		Log::GetCoreLogger()->error(
			"The game module failed to {} (result {}).",
			operation,
			static_cast<int>(result));
		m_IsRunning = false;
		return false;
	}

	void MODWIN_ABI_CALL Engine::ApiLog(
		void* context, const uint32_t level, const char* message) noexcept
	{
		if (context == nullptr || message == nullptr)
		{
			return;
		}
		try
		{
			switch (level)
			{
			case MODWIN_LOG_TRACE:
				Log::GetClientLogger()->trace("{}", message);
				break;
			case MODWIN_LOG_WARNING:
				Log::GetClientLogger()->warn("{}", message);
				break;
			case MODWIN_LOG_ERROR:
				Log::GetClientLogger()->error("{}", message);
				break;
			case MODWIN_LOG_INFO:
			default:
				Log::GetClientLogger()->info("{}", message);
				break;
			}
		}
		catch (...)
		{
			// Exceptions must never cross the C ABI boundary.
		}
	}

	uint8_t MODWIN_ABI_CALL Engine::ApiInputKeyDown(
		void* context, const uint32_t keyCode) noexcept
	{
		return context != nullptr &&
		       InputHandler::GetInstance()->IsKeyDown(static_cast<SDL_Scancode>(keyCode));
	}

	uint8_t MODWIN_ABI_CALL Engine::ApiInputKeyPressed(
		void* context, const uint32_t keyCode) noexcept
	{
		return context != nullptr &&
		       InputHandler::GetInstance()->WasKeyPressed(static_cast<SDL_Scancode>(keyCode));
	}

	uint8_t MODWIN_ABI_CALL Engine::ApiInputKeyReleased(
		void* context, const uint32_t keyCode) noexcept
	{
		return context != nullptr &&
		       InputHandler::GetInstance()->WasKeyReleased(static_cast<SDL_Scancode>(keyCode));
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiLoadTexture(
		void* context,
		const char* textureId,
		const char* resourceDirectory) noexcept
	{
		if (context == nullptr || textureId == nullptr || textureId[0] == '\0' ||
		    resourceDirectory == nullptr || resourceDirectory[0] == '\0')
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		try
		{
			return TextureManager::GetInstance()->Load(textureId, resourceDirectory)
				       ? MODWIN_RESULT_OK
				       : MODWIN_RESULT_NOT_FOUND;
		}
		catch (...)
		{
			return MODWIN_RESULT_INTERNAL_ERROR;
		}
	}

	ModwinEntityHandle MODWIN_ABI_CALL Engine::ApiCreateEntity(
		void* context, const ModwinEntityCreateInfo* createInfo) noexcept
	{
		if (context == nullptr || createInfo == nullptr ||
		    createInfo->struct_size < MODWIN_ENTITY_CREATE_INFO_V1_SIZE ||
		    (createInfo->flags & ~MODWIN_ENTITY_HAS_KINEMATIC_BODY) != 0U ||
		    (createInfo->flip_mode & ~(MODWIN_FLIP_HORIZONTAL | MODWIN_FLIP_VERTICAL)) != 0U ||
		    createInfo->texture_id == nullptr || createInfo->texture_id[0] == '\0' ||
		    !std::isfinite(createInfo->position.x) ||
		    !std::isfinite(createInfo->position.y) ||
		    !std::isfinite(createInfo->sprite_size.x) ||
		    !std::isfinite(createInfo->sprite_size.y) ||
		    createInfo->sprite_size.x <= 0.0F || createInfo->sprite_size.y <= 0.0F ||
		    !std::isfinite(createInfo->maximum_speed) || createInfo->maximum_speed < 0.0F ||
		    !std::isfinite(createInfo->acceleration) || createInfo->acceleration < 0.0F ||
		    !std::isfinite(createInfo->deceleration) || createInfo->deceleration < 0.0F)
		{
			if (context != nullptr)
			{
				Log::GetCoreLogger()->error(
					"Tried to create entity: {} but failed because because createInfo contained invalid data.",
					createInfo->texture_id);
			}
			return MODWIN_INVALID_ENTITY_HANDLE;
		}
		try
		{
			return static_cast<Engine*>(context)->m_RuntimeWorld.CreateEntity(*createInfo);
		}
		catch (...)
		{
			Log::GetCoreLogger()->error("Tried to create entity: {} but failed at RuntimeWorld couldnt create it.",
				createInfo->texture_id);
			return MODWIN_INVALID_ENTITY_HANDLE;
		}
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiDestroyEntity(
		void* context, const ModwinEntityHandle entity) noexcept
	{
		if (context == nullptr || entity == MODWIN_INVALID_ENTITY_HANDLE)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		return static_cast<Engine*>(context)->m_RuntimeWorld.DestroyEntity(entity)
			       ? MODWIN_RESULT_OK
			       : MODWIN_RESULT_NOT_FOUND;
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetEntityPosition(
		void* context, const ModwinEntityHandle entity, ModwinVec2* position) noexcept
	{
		if (context == nullptr || entity == MODWIN_INVALID_ENTITY_HANDLE || position == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		Vector2D enginePosition;
		if (!static_cast<Engine*>(context)->m_RuntimeWorld.GetPosition(entity, enginePosition))
		{
			return MODWIN_RESULT_NOT_FOUND;
		}
		position->x = enginePosition.X;
		position->y = enginePosition.Y;
		return MODWIN_RESULT_OK;
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiSubmitEntityCommands(
		void* context,
		const ModwinEntityCommand* commands,
		const uint32_t commandCount) noexcept
	{
		if (context == nullptr || (commandCount > 0U && commands == nullptr))
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		Engine& engine = *static_cast<Engine*>(context);
		try
		{
			for (uint32_t index = 0; index < commandCount; ++index)
			{
				const ModwinEntityCommand& command = commands[index];
				if (command.struct_size < MODWIN_ENTITY_COMMAND_V1_SIZE ||
				    command.entity == MODWIN_INVALID_ENTITY_HANDLE)
				{
					return MODWIN_RESULT_INVALID_ARGUMENT;
				}

				bool applied = false;
				switch (command.type)
				{
				case MODWIN_COMMAND_SET_KINEMATIC_INPUT:
					if (!std::isfinite(command.value0) || !std::isfinite(command.value1))
					{
						return MODWIN_RESULT_INVALID_ARGUMENT;
					}
					applied = engine.m_RuntimeWorld.SetKinematicInput(
						command.entity, { command.value0, command.value1 });
					break;
				case MODWIN_COMMAND_SET_ANIMATION:
					if (command.data0 > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
					    command.data1 == 0U ||
					    command.data1 > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
					    command.data2 == 0U ||
					    command.data2 > static_cast<uint32_t>(std::numeric_limits<int>::max()))
					{
						return MODWIN_RESULT_INVALID_ARGUMENT;
					}
					applied = engine.m_RuntimeWorld.SetAnimation(
						command.entity,
						static_cast<int>(command.data0),
						static_cast<int>(command.data1),
						static_cast<int>(command.data2));
					break;
				case MODWIN_COMMAND_SET_POSITION:
					if (!std::isfinite(command.value0) || !std::isfinite(command.value1))
					{
						return MODWIN_RESULT_INVALID_ARGUMENT;
					}
					applied = engine.m_RuntimeWorld.SetPosition(
						command.entity, { command.value0, command.value1 });
					break;
				case MODWIN_COMMAND_SET_ROTATION:
					if (!std::isfinite(command.value0))
					{
						return MODWIN_RESULT_INVALID_ARGUMENT;
					}
					applied = engine.m_RuntimeWorld.SetRotation(command.entity, command.value0);
					break;
				default:
					return MODWIN_RESULT_INVALID_ARGUMENT;
				}

				if (!applied)
				{
					return MODWIN_RESULT_NOT_FOUND;
				}
			}
			return MODWIN_RESULT_OK;
		}
		catch (...)
		{
			return MODWIN_RESULT_INTERNAL_ERROR;
		}
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetEntityCollisionBounds(void* engine_context, ModwinEntityHandle handle,
		ModwinRect* out_bounds)
	{
		if (engine_context == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(engine_context);
		if (!engine->m_RuntimeWorld.GetCollisionBounds(handle, out_bounds))
		{
			Log::GetCoreLogger()->error("Unable to get CollisionBounds for entity {}, {}", handle);
			return MODWIN_RESULT_NOT_FOUND;
		}
		return MODWIN_RESULT_OK;;
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiSetCameraZoom(void* context, float targetZoom)
	{
		if (context == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(context);
		engine->m_GameState.camera.SetTargetZoom(targetZoom);
		return MODWIN_RESULT_OK;
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiSetCameraTarget(
		void* context, const ModwinEntityHandle entity) noexcept
	{
		if (context == nullptr || entity == MODWIN_INVALID_ENTITY_HANDLE)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(context);
		engine->m_GameState.camera.SetFollowTarget(entity);
		return MODWIN_RESULT_OK;
	}

	ModwinResult Engine::ApiPlayMusic(void* engine_context, const char* sound_id)
	{
		if (engine_context == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(engine_context);
		engine->m_AudioManager.PlayMusic(sound_id);
		return MODWIN_RESULT_OK;
	}

	ModwinResult Engine::ApiPlaySFX(void* engine_context, const char* sound_id, float volume)
	{
		if (engine_context == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(engine_context);
		engine->m_AudioManager.PlaySfx(sound_id, volume);
		return MODWIN_RESULT_OK;
	}

	uint32_t MODWIN_ABI_CALL Engine::ApiGetMapObjectCount(void* engine_context) noexcept
	{
		if (engine_context == nullptr)
		{
			return 0U;
		}

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return 0U;
		}

		const std::size_t count = engine->m_ActiveDocument->map.GetMapObjects().size();

		return count > std::numeric_limits<uint32_t>::max()
			       ? std::numeric_limits<uint32_t>::max()
			       : static_cast<uint32_t>(count);
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetMapObjectProperty(void* engine_context, uint32_t index, const char* key,
		char* out_value, uint32_t out_capacity) noexcept
	{
		if (engine_context == nullptr || key == nullptr || out_value == nullptr || out_capacity == 0U)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& objects = engine->m_ActiveDocument->map.GetMapObjects();
		if (index >= objects.size())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& props = objects[index].properties;
		const auto it = props.find(key);
		if (it == props.end())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		return CopyStringToBuffer(it->second, out_value, out_capacity);
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetMapObjectPropertyAt(void* engine_context, uint32_t object_index,
		uint32_t property_index, char* out_key, uint32_t key_capacity, char* out_value,
		uint32_t value_capacity) noexcept
	{
		if (engine_context == nullptr ||
		    out_key == nullptr || key_capacity == 0U ||
		    out_value == nullptr || value_capacity == 0U)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& objects = engine->m_ActiveDocument->map.GetMapObjects();
		if (object_index >= objects.size())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& props = objects[object_index].properties;
		if (property_index >= props.size())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto it = std::next(props.begin(), static_cast<std::ptrdiff_t>(property_index));
		const ModwinResult keyResult = CopyStringToBuffer(it->first, out_key, key_capacity);
		if (keyResult != MODWIN_RESULT_OK)
		{
			return keyResult;
		}
		return CopyStringToBuffer(it->second, out_value, value_capacity);
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetMapObjectPropertyCount(
		void* engine_context, uint32_t object_index, uint32_t* out_count) noexcept
	{
		if (engine_context == nullptr || out_count == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		*out_count = 0U;

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& objects = engine->m_ActiveDocument->map.GetMapObjects();
		if (object_index >= objects.size())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const std::size_t count = objects[object_index].properties.size();
		if (count > std::numeric_limits<uint32_t>::max())
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		*out_count = static_cast<uint32_t>(count);
		return MODWIN_RESULT_OK;
	}

	uint8_t __cdecl Engine::ApiIsRectSolid(void* engine_context, ModwinRect world_rect)
	{
		if (engine_context == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return MODWIN_RESULT_NOT_FOUND;
		}
		Aabb rect{
			{ world_rect.minimum.x, world_rect.minimum.y },
			{ world_rect.maximum.x, world_rect.maximum.y }
		};
		bool result = engine->m_GameState.collisionWorld.OverlapsSolidTiles(rect);
		return result ? MODWIN_RESULT_RECT_IS_SOLID : MODWIN_RESULT_NOT_FOUND;
	}

	ModwinResult MODWIN_ABI_CALL Engine::ApiGetMapObject(void* engine_context, uint32_t index,
		ModwinMapObject* out_object) noexcept
	{
		if (engine_context == nullptr || out_object == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		const auto* engine = static_cast<const Engine*>(engine_context);
		if (!engine->m_ActiveDocument)
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const auto& objects = engine->m_ActiveDocument->map.GetMapObjects();
		if (index >= objects.size())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const MapObject& object = objects[index];
		out_object->map_object_id = object.id;
		out_object->name = object.name.c_str();
		out_object->type = object.type.c_str();
		out_object->position = { object.position.X, object.position.Y };
		out_object->size = { object.size.X, object.size.Y };

		return MODWIN_RESULT_OK;
	}

	ModwinResult Engine::ApiGetMapObjectProperties(void* engine_context, uint32_t index, const char* key,
		char* out_value, uint32_t out_capacity) noexcept
	{
		if (!engine_context || !key || !out_value || out_capacity == 0)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		auto* engine = static_cast<Engine*>(engine_context);
		const auto& objects = engine->m_ActiveDocument->map.GetMapObjects();

		if (index >= objects.size())
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		const auto& props = objects[index].properties;
		auto it = props.find(key);
		if (it == props.end())
		{
			return MODWIN_RESULT_NOT_FOUND;
		}

		const std::string& val = it->second;

		if (val.size() + 1 > out_capacity)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}

		std::memcpy(out_value, val.data(), val.size());
		out_value[val.size()] = '\0';

		return MODWIN_RESULT_OK;
	}

	ModwinResult Engine::ApiSetEntityTexture(void* engine_context, ModwinEntityHandle entity, const char* texture_id)
	{
		if (engine_context == nullptr || entity == MODWIN_INVALID_ENTITY_HANDLE || texture_id == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		auto* engine = static_cast<Engine*>(engine_context);
		return engine->m_RuntimeWorld.SetTexture(entity, texture_id) ? MODWIN_RESULT_OK : MODWIN_RESULT_INTERNAL_ERROR;
	}

	void Engine::HandlePlayModeTransition()
	{
		if (m_EditorState.mode == m_PreviousEditorMode)
		{
			return;
		}
		if (m_ActiveDocument->map.GetMapMetaData().music.has_value())
		{
			m_AudioManager.PlayMusic(m_ActiveDocument->map.GetMapMetaData().music.value().string());
		}
		m_FixedStepAccumulator = 0.0F;
		if (m_EditorState.mode == EditorMode::Play && m_ActiveDocument.has_value())
		{
			if (!m_GameState.collisionWorld.BuildFromMap(m_ActiveDocument->map))
			{
				Log::GetCoreLogger()->error("Could not build collision world from map.");
				m_IsRunning = false;
				return;
			}

			m_RuntimeWorld.Clear();
			const ModwinMapInfo mapInfo{
				static_cast<uint32_t>(sizeof(ModwinMapInfo)),
				m_ActiveDocument->map.GetWidth(),
				m_ActiveDocument->map.GetHeight(),
				m_ActiveDocument->map.GetTileWidth(),
				m_ActiveDocument->map.GetTileHeight()
			};
			HandleGameResult(
				m_GameApi.enter_play(m_GameApi.game_context, &mapInfo),
				"enter play mode");
		}
		else
		{
			HandleGameResult(
				m_GameApi.exit_play(m_GameApi.game_context),
				"exit play mode");
			m_RuntimeWorld.Clear();
		}
		m_PreviousEditorMode = m_EditorState.mode;
	}

	Camera2D& Engine::GetActiveCamera()
	{
		return m_EditorState.mode == EditorMode::Edit
			       ? m_EditorState.camera
			       : m_GameState.camera.GetCamera();
	}
}
