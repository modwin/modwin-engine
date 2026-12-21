#include "game/GameSession.h"

#include <algorithm>
#include <cmath>

#include "game/EnemySprite.h"
#include "game/PlayerSprite.h"

namespace
{
	bool Overlaps(ModwinRect entity_a, ModwinRect entity_b)
	{
		return entity_a.minimum.x < entity_b.maximum.x &&
		       entity_a.maximum.x > entity_b.minimum.x &&
		       entity_a.minimum.y < entity_b.maximum.y &&
		       entity_a.maximum.y > entity_b.minimum.y;
	}
}

namespace Modwin
{
	ModwinGameApi GameSession::CreateApi() noexcept
	{
		ModwinGameApi api{};
		api.abi_version = MODWIN_GAME_ABI_VERSION;
		api.struct_size = static_cast<uint32_t>(sizeof(ModwinGameApi));
		api.game_context = this;
		api.initialize = &GameSession::InitializeCallback;
		api.shutdown = &GameSession::ShutdownCallback;
		api.enter_play = &GameSession::EnterPlayCallback;
		api.exit_play = &GameSession::ExitPlayCallback;
		api.capture_input = &GameSession::CaptureInputCallback;
		api.fixed_update = &GameSession::FixedUpdateCallback;
		api.update = &GameSession::UpdateCallback;
		return api;
	}

	ModwinResult GameSession::Initialize(const ModwinEngineApi* engineApi) noexcept
	{
		if (engineApi == nullptr ||
		    engineApi->abi_version != MODWIN_GAME_ABI_VERSION ||
		    engineApi->struct_size < MODWIN_ENGINE_API_V1_SIZE ||
		    engineApi->struct_size < offsetof(ModwinEngineApi, get_entity_collision_bounds) +
		    sizeof(engineApi->get_entity_collision_bounds) ||
		    engineApi->load_texture == nullptr ||
		    engineApi->create_entity == nullptr ||
		    engineApi->destroy_entity == nullptr ||
		    engineApi->input_key_down == nullptr ||
		    engineApi->input_key_pressed == nullptr ||
		    engineApi->submit_entity_commands == nullptr ||
		    engineApi->get_entity_collision_bounds == nullptr)
		{
			return MODWIN_RESULT_INCOMPATIBLE_ABI;
		}
		m_Engine = engineApi;
		m_Engine->set_camera_zoom(m_Engine->engine_context, 1.15F);
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::Shutdown() noexcept
	{
		const ModwinResult exitResult = ExitPlay();
		m_Engine = nullptr;
		return exitResult;
	}

	ModwinResult GameSession::EnterPlay(const ModwinMapInfo* mapInfo) noexcept
	{
		if (!m_HasSavedWorldState)
		{
			m_SavedStates.clear();
			const uint32_t count = m_Engine->get_map_object_count(m_Engine->engine_context);
			for (uint32_t i = 0; i < count; ++i)
			{
				ModwinMapObject obj{};
				if (m_Engine->get_map_object == nullptr || m_Engine->get_map_object(m_Engine->engine_context, i, &obj)
				    != MODWIN_RESULT_OK)
				{
					continue;
				}
				SavedEntityState state{};
				state.type = obj.type ? obj.type : "";
				state.name = obj.name ? obj.name : "";
				state.position = obj.position;
				state.windupFrames = obj.windup_frames ? obj.windup_frames : 0;;
				state.hp = obj.hp ? obj.hp : 0;
				state.size = obj.size;
				char weaponBuffer[256]{};
				char textureBuffer[256]{};
				ModwinResult result = m_Engine->get_map_object_property(
					m_Engine->engine_context,
					i,
					"texture",
					textureBuffer,
					static_cast<uint32_t>(sizeof(textureBuffer)));
				if (result == MODWIN_RESULT_OK)
				{
					state.textureId = textureBuffer;
				}
				result = m_Engine->get_map_object_property(
					m_Engine->engine_context,
					i,
					"weapon",
					weaponBuffer,
					static_cast<uint32_t>(sizeof(weaponBuffer)));
				if (result == MODWIN_RESULT_OK)
				{
					state.weaponType = weaponBuffer;
				}
				result = m_Engine->get_map_object_property(
					m_Engine->engine_context,
					i,
					"hp",
					textureBuffer,
					static_cast<uint32_t>(sizeof(textureBuffer)));
				if (result == MODWIN_RESULT_OK)
				{
					state.hp = obj.hp;
				}

				m_SavedStates.push_back(std::move(state));
			}
			m_HasSavedWorldState = true;
		}

		SpawnFromSavedStates();
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::ExitPlay() noexcept
	{
		if (m_Engine != nullptr)
		{
			if (m_PlayerSprite != nullptr)
			{
				m_PlayerSprite->CancelAttack(*m_Engine);
			}
			for (const auto& sprite: m_Sprites)
			{
				const size_t idx = sprite->GetSavedStateIndex();
				if (idx < m_SavedStates.size())
				{
					sprite->SaveState(*m_Engine, m_SavedStates[idx]);
				}

				if (sprite->GetHandle() != MODWIN_INVALID_ENTITY_HANDLE)
				{
					m_Engine->destroy_entity(m_Engine->engine_context, sprite->GetHandle());
				}
			}
		}
		m_PlayerSprite = nullptr;
		m_Sprites.clear();
		m_Player = MODWIN_INVALID_ENTITY_HANDLE;
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::CaptureInput(const bool acceptPlayerInput) noexcept
	{
		if (m_Engine == nullptr)
		{
			return MODWIN_RESULT_INTERNAL_ERROR;
		}
		if (!acceptPlayerInput)
		{
			m_PendingInput = {};
			return MODWIN_RESULT_OK;
		}

		const auto down = [this](const GameAction action)
		{
			return m_Engine->input_key_down(
				       m_Engine->engine_context, m_Bindings.Get(action)) != 0U;
		};
		m_PendingInput.movementX =
				(down(GameAction::MoveRight) ? 1.0F : 0.0F) -
				(down(GameAction::MoveLeft) ? 1.0F : 0.0F);
		m_PendingInput.movementY =
				(down(GameAction::MoveDown) ? 1.0F : 0.0F) -
				(down(GameAction::MoveUp) ? 1.0F : 0.0F);
		m_PendingInput.attackPressed = m_PendingInput.attackPressed ||
		                               m_Engine->input_key_pressed(
			                               m_Engine->engine_context, m_Bindings.Get(GameAction::Attack)) != 0U;
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::FixedUpdate(const float deltaSeconds) noexcept
	{
		if (m_Engine == nullptr || m_PlayerSprite == nullptr || m_Player == MODWIN_INVALID_ENTITY_HANDLE ||
		    !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0F)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		m_PlayerSprite->SetInput(m_PendingInput.movementX, m_PendingInput.movementY, m_PendingInput.attackPressed);
		m_PendingInput.attackPressed = false;
		for (auto& sprite: m_Sprites)
		{
			sprite.get()->Update(deltaSeconds, *m_Engine);
		}
		if (m_PlayerSprite->HasActiveHitbox())
		{
			ModwinRect playerBounds{};
			if (m_Engine->get_entity_collision_bounds(
				m_Engine->engine_context, m_Player, &playerBounds) == MODWIN_RESULT_OK)
			{
				ModwinRect attackHitbox{};
				if (m_PlayerSprite->GetAttackHitbox(playerBounds, attackHitbox))
				{
					for (const auto& sprite: m_Sprites)
					{
						const ModwinEntityHandle entityHandle = sprite->GetHandle();
						if (entityHandle == m_Player || entityHandle == MODWIN_INVALID_ENTITY_HANDLE ||
						    sprite->IsPendingDestroy())
						{
							continue;
						}

						ModwinRect targetBounds{};
						if (m_Engine->get_entity_collision_bounds(
							m_Engine->engine_context, entityHandle, &targetBounds) != MODWIN_RESULT_OK ||
						    !Overlaps(attackHitbox, targetBounds))
						{
							continue;
						}

						if (m_PlayerSprite->RegisterAttackHit(*m_Engine))
						{
							if (m_Engine->log != nullptr)
							{
								m_Engine->log(m_Engine->engine_context, MODWIN_LOG_INFO, "Player hit entity!!");
							}
							break;
						}
					}
				}
			}
		}
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::Update(const float deltaSeconds) noexcept
	{
		return std::isfinite(deltaSeconds) && deltaSeconds >= 0.0F
			       ? MODWIN_RESULT_OK
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult GameSession::SpawnFromSavedStates()
	{
		m_PlayerSprite = nullptr;
		m_Sprites.clear();
		m_Player = MODWIN_INVALID_ENTITY_HANDLE;

		for (size_t i = 0; i < m_SavedStates.size(); ++i)
		{
			const SavedEntityState& state = m_SavedStates[i];
			if (!state.alive)
			{
				continue;
			}
			if (state.type == "player")
			{
				auto player = std::make_unique<PlayerSprite>(*m_Engine, state, i);
				m_Player = player->GetHandle();
				m_PlayerSprite = player.get();
				m_Sprites.push_back(std::move(player));
			}
			else if (state.type == "enemy")
			{
				const char hp = static_cast<char>(state.hp);
				const std::string msg = "Enemy found with name = " + state.name + " and hp = " + hp;
				m_Engine->log(m_Engine->engine_context, MODWIN_LOG_INFO, msg.c_str());
				auto entity = std::make_unique<EnemySprite>(*m_Engine, state, i);
				if (entity != MODWIN_INVALID_ENTITY_HANDLE)
				{
					m_Sprites.push_back(std::make_unique<EnemySprite>(*m_Engine, state, i));
				}
			}
		}
		return MODWIN_RESULT_OK;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::InitializeCallback(
		void* context, const ModwinEngineApi* engineApi) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->Initialize(engineApi)
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::ShutdownCallback(void* context) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->Shutdown()
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::EnterPlayCallback(
		void* context, const ModwinMapInfo* mapInfo) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->EnterPlay(mapInfo)
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::ExitPlayCallback(void* context) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->ExitPlay()
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::CaptureInputCallback(
		void* context, const uint8_t acceptPlayerInput) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->CaptureInput(acceptPlayerInput != 0U)
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::FixedUpdateCallback(
		void* context, const float deltaSeconds) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->FixedUpdate(deltaSeconds)
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL GameSession::UpdateCallback(
		void* context, const float deltaSeconds) noexcept
	{
		return context != nullptr
			       ? static_cast<GameSession*>(context)->Update(deltaSeconds)
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}
}
