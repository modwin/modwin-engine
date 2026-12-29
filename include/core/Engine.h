#pragma once

#include "core/ResourcePaths.h"
#include "editor/EditorController.h"
#include "game/GameCamera.h"
#include "editor/EditorState.h"
#include "editor/EditorUI.h"
#include "graphics/MapDocument.h"
#include "modwin/abi/ModwinGameApi.h"
#include "runtime/RuntimeWorld.h"
#include "time/Time.h"

#include <optional>

#include "audio/AudioManager.h"
#include "game/GameState.h"

struct SDL_Renderer;
struct SDL_Window;

namespace Modwin
{
	class Engine
	{
		public:
			Engine(const Engine&) = delete;

			Engine& operator=(const Engine&) = delete;

			static Engine* GetInstance()
			{
				static Engine instance;
				return &instance;
			}

			bool Init(
				ModwinGameApi gameApi,
				ProjectContext projectContext = {});

			void Run();

			[[nodiscard]] bool LoadTextures() const;

			[[nodiscard]] bool LoadSfx();

			void Quit();

			[[nodiscard]] bool IsRunning() const noexcept;

			[[nodiscard]] SDL_Renderer* GetRenderer() const noexcept;

			~Engine() = default;

		private:
			Engine() = default;

			bool InitImGui();

			bool ProcessEvents();

			bool LoadProjectResources();

			[[nodiscard]] bool ValidateGameApi(const ModwinGameApi& gameApi) const;

			void BuildEngineApi() noexcept;

			bool HandleGameResult(ModwinResult result, const char* operation);

			void HandlePlayModeTransition();

			Camera2D& GetActiveCamera();

			void UpdatePlayMode(float frame_delta_seconds);

			void UpdateEditMode(float frame_delta_seconds);

			void Update(float frameDeltaSeconds);

			void RenderEditorHighlights(float x, float y);

			void Render();

			static void MODWIN_ABI_CALL ApiLog(
				void* context, uint32_t level, const char* message) noexcept;

			static uint8_t MODWIN_ABI_CALL ApiInputKeyDown(
				void* context, uint32_t keyCode) noexcept;

			static uint8_t MODWIN_ABI_CALL ApiInputKeyPressed(
				void* context, uint32_t keyCode) noexcept;

			static uint8_t MODWIN_ABI_CALL ApiInputKeyReleased(
				void* context, uint32_t keyCode) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiLoadTexture(
				void* context, const char* textureId, const char* resourceDirectory) noexcept;

			static ModwinEntityHandle MODWIN_ABI_CALL ApiCreateEntity(
				void* context, const ModwinEntityCreateInfo* createInfo) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiDestroyEntity(
				void* context, ModwinEntityHandle entity) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiSetEntityTexture(void* engine_context, ModwinEntityHandle entity,
				const char* texture_id);

			static ModwinResult MODWIN_ABI_CALL ApiGetEntityPosition(
				void* context, ModwinEntityHandle entity, ModwinVec2* position) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiSubmitEntityCommands(
				void* context, const ModwinEntityCommand* commands, uint32_t commandCount) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetEntityCollisionBounds(void* engine_context,
				ModwinEntityHandle handle, ModwinRect* out_bounds);

			static ModwinResult MODWIN_ABI_CALL ApiPlayMusic(void* engine_context, const char* sound_id);

			static ModwinResult MODWIN_ABI_CALL ApiPlaySFX(void* engine_context, const char* sound_id, float volume);

			static ModwinResult MODWIN_ABI_CALL ApiSetCameraTarget(void* context, ModwinEntityHandle entity) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiSetCameraZoom(void* context, float targetZoom);

			static uint32_t MODWIN_ABI_CALL ApiGetMapObjectCount(void* engine_context) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetMapObjectProperties(void* engine_context, uint32_t index,
				const char* key, char* out_value, uint32_t out_capacity) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetMapObject(void* engine_context, uint32_t index,
				ModwinMapObject* out_object) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetMapObjectProperty(void* engine_context, uint32_t index,
				const char* key, char* out_value, uint32_t out_capacity) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetMapObjectPropertyAt(void* engine_context, uint32_t object_index,
				uint32_t property_index, char* out_key, uint32_t key_capacity, char* out_value,
				uint32_t value_capacity) noexcept;

			static ModwinResult MODWIN_ABI_CALL ApiGetMapObjectPropertyCount(void* engine_context,
				uint32_t object_index, uint32_t* out_count) noexcept;

			static uint8_t MODWIN_ABI_CALL ApiIsRectSolid(void* engine_context, ModwinRect world_rect);

			AudioManager m_AudioManager;
			ModwinGameApi m_GameApi{};
			ModwinEngineApi m_EngineApi{};
			RuntimeWorld m_RuntimeWorld;
			bool m_GameInitialized = false;
			ProjectContext m_ProjectContext;
			std::optional<MapDocument> m_ActiveDocument;
			EditorState m_EditorState;
			EditorMode m_PreviousEditorMode = EditorMode::Edit;
			GameState m_GameState;
			EditorUI m_EditorUI;
			EditorController m_EditorController;
			MapViewport m_MapViewport;
			FrameClock m_FrameClock;
			float m_FixedStepAccumulator = 0.0F;
			bool m_CloseConfirmationRequested = false;
			SDL_Renderer* m_Renderer = nullptr;
			SDL_Window* m_Window = nullptr;
			bool m_IsRunning = false;
	};
}
