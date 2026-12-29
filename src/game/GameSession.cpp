#include "game/GameSession.h"

#include <algorithm>
#include <cmath>

#include "game/EnemySprite.h"
#include "game/PlayerSprite.h"
#include "game/ProjectileSprite.h"
#include "game/SpriteFactory.h"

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
		    engineApi->get_entity_position == nullptr ||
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
		if (m_Engine == nullptr)
		{
			return MODWIN_RESULT_INTERNAL_ERROR;
		}

		if (!m_HasSavedWorldState)
		{
			m_Definitions.clear();
			m_SavedStates.clear();

			if (m_Engine->get_map_object_count != nullptr && m_Engine->get_map_object != nullptr)
			{
				const uint32_t count = m_Engine->get_map_object_count(m_Engine->engine_context);
				m_Definitions.reserve(count);
				m_SavedStates.reserve(count);

				for (uint32_t i = 0U; i < count; ++i)
				{
					ModwinMapObject obj{};
					if (m_Engine->get_map_object(m_Engine->engine_context, i, &obj) != MODWIN_RESULT_OK)
					{
						continue;
					}

					MapEntityDefinition def{};
					def.mapObjectId = obj.map_object_id;
					def.name = obj.name ? obj.name : "";
					def.archetype = obj.type ? obj.type : "";
					def.authoredPosition = obj.position;
					def.size = obj.size;
					LoadMapObjectProperties(i, def.properties);

					SavedEntityState state{};
					state.mapObjectId = def.mapObjectId;
					state.position = def.authoredPosition;
					state.hp = GetIntProperty(def, "hp", 1);
					state.equippedWeapon = GetProperty(def, "weapon", "none");
					state.alive = true;

					m_Definitions.push_back(std::move(def));
					m_SavedStates.push_back(std::move(state));
				}
			}
			m_HasSavedWorldState = true;
		}

		return SpawnFromSavedStates();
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

		ModwinVec2 playerPos{};
		const bool hasPlayerPos =
				m_Engine->get_entity_position(m_Engine->engine_context, m_Player, &playerPos) == MODWIN_RESULT_OK;

		for (auto& sprite: m_Sprites)
		{
			if (sprite->GetType() == SpriteType::Enemy)
			{
				static_cast<EnemySprite*>(sprite.get())->SetTarget(playerPos, hasPlayerPos);
			}
		}

		for (auto& sprite: m_Sprites)
		{
			if (!sprite->IsPendingDestroy())
			{
				sprite->Update(deltaSeconds, *m_Engine);
			}
		}

		ProjectileSpawnInfo pendingProjectile{};
		if (m_PlayerSprite->ConsumePendingProjectile(pendingProjectile))
		{
			auto projectile = std::make_unique<ProjectileSprite>(*m_Engine, pendingProjectile);
			if (projectile->GetHandle() != MODWIN_INVALID_ENTITY_HANDLE && !projectile->IsPendingDestroy())
			{
				m_Sprites.push_back(std::move(projectile));
			}
			else if (projectile->GetHandle() != MODWIN_INVALID_ENTITY_HANDLE)
			{
				m_Engine->destroy_entity(m_Engine->engine_context, projectile->GetHandle());
			}
		}

		if (m_PlayerSprite->HasActiveHitbox())
		{
			ModwinRect playerBounds{};
			ModwinRect attackHitbox{};
			if (m_Engine->get_entity_collision_bounds(
				    m_Engine->engine_context, m_Player, &playerBounds) == MODWIN_RESULT_OK &&
			    m_PlayerSprite->GetAttackHitbox(playerBounds, attackHitbox))
			{
				for (const auto& sprite: m_Sprites)
				{
					const ModwinEntityHandle entityHandle = sprite->GetHandle();
					if (sprite->GetType() != SpriteType::Enemy ||
					    entityHandle == m_Player || entityHandle == MODWIN_INVALID_ENTITY_HANDLE ||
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
						static_cast<EnemySprite*>(sprite.get())->TakeDamage(
							m_PlayerSprite->GetAttackDamage(), *m_Engine, deltaSeconds);

						if (m_Engine->log != nullptr)
						{
							m_Engine->log(m_Engine->engine_context, MODWIN_LOG_INFO, "Player hit entity!");
						}
						break;
					}
				}
			}
		}

		for (const auto& sprite: m_Sprites)
		{
			if (sprite->GetType() != SpriteType::Projectile || sprite->IsPendingDestroy())
			{
				continue;
			}

			auto* projectile = static_cast<ProjectileSprite*>(sprite.get());
			const ModwinEntityHandle projHandle = projectile->GetHandle();
			if (projHandle == MODWIN_INVALID_ENTITY_HANDLE)
			{
				continue;
			}

			ModwinRect projBounds{};
			if (m_Engine->get_entity_collision_bounds(
				    m_Engine->engine_context, projHandle, &projBounds) != MODWIN_RESULT_OK)
			{
				continue;
			}

			for (const auto& target: m_Sprites)
			{
				if (target->GetType() != SpriteType::Enemy || target->IsPendingDestroy())
				{
					continue;
				}

				const ModwinEntityHandle targetHandle = target->GetHandle();
				if (targetHandle == MODWIN_INVALID_ENTITY_HANDLE ||
				    targetHandle == projectile->GetInstigator())
				{
					continue;
				}

				ModwinRect targetBounds{};
				if (m_Engine->get_entity_collision_bounds(
					    m_Engine->engine_context, targetHandle, &targetBounds) != MODWIN_RESULT_OK ||
				    !Overlaps(projBounds, targetBounds))
				{
					continue;
				}

				static_cast<EnemySprite*>(target.get())->TakeDamage(
					projectile->GetDamage(), *m_Engine, deltaSeconds);
				projectile->OnHitEntity(*m_Engine);
				break;
			}
		}

		SweepDestroyedEntities();
		return MODWIN_RESULT_OK;
	}

	ModwinResult GameSession::Update(const float deltaSeconds) noexcept
	{
		return std::isfinite(deltaSeconds) && deltaSeconds >= 0.0F
			       ? MODWIN_RESULT_OK
			       : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	void GameSession::SweepDestroyedEntities() noexcept
	{
		auto it = m_Sprites.begin();
		while (it != m_Sprites.end())
		{
			if (!(*it)->IsPendingDestroy())
			{
				++it;
				continue;
			}

			const std::size_t idx = (*it)->GetSavedStateIndex();
			if (idx < m_SavedStates.size())
			{
				(*it)->SaveState(*m_Engine, m_SavedStates[idx]);
			}
			const ModwinEntityHandle handle = (*it)->GetHandle();
			if (handle != MODWIN_INVALID_ENTITY_HANDLE)
			{
				m_Engine->destroy_entity(m_Engine->engine_context, handle);
			}
			it = m_Sprites.erase(it);
		}
	}

	ModwinResult GameSession::SpawnFromSavedStates()
	{
		m_PlayerSprite = nullptr;
		m_Sprites.clear();
		m_Player = MODWIN_INVALID_ENTITY_HANDLE;

		for (std::size_t i = 0; i < m_Definitions.size() && i < m_SavedStates.size(); ++i)
		{
			const MapEntityDefinition& def = m_Definitions[i];
			const SavedEntityState& state = m_SavedStates[i];
			if (!state.alive)
			{
				continue;
			}

			auto sprite = CreateSpriteFromDefinition(*m_Engine, def, state, i);
			if (!sprite)
			{
				continue;
			}

			const bool requiresHandle =
					sprite->GetType() == SpriteType::Player ||
					sprite->GetType() == SpriteType::Enemy;
			if (requiresHandle && sprite->GetHandle() == MODWIN_INVALID_ENTITY_HANDLE)
			{
				continue;
			}

			if (sprite->GetType() == SpriteType::Player)
			{
				m_Player = sprite->GetHandle();
				m_PlayerSprite = dynamic_cast<PlayerSprite*>(sprite.get());
			}

			m_Sprites.push_back(std::move(sprite));
		}

		return MODWIN_RESULT_OK;
	}

	void GameSession::GetMapObjectProperties(uint32_t obj_index, const uint32_t* property_count, char* key_out,
		char* data_out) const
	{
		for (uint32_t i = 0; i < *property_count; ++i)
		{
			m_Engine->get_map_object_property_at(m_Engine->engine_context, obj_index, i,
				key_out, sizeof(key_out), data_out, sizeof(data_out));
		}
	}

	void GameSession::LoadMapObjectProperties(uint32_t objectIndex, PropertyBag& outProperties) const
	{
		if (m_Engine->get_map_object_property_count == nullptr ||
		    m_Engine->get_map_object_property_at == nullptr)
		{
			return;
		}

		uint32_t propertyCount = 0U;
		if (m_Engine->get_map_object_property_count(
			    m_Engine->engine_context, objectIndex, &propertyCount) != MODWIN_RESULT_OK)
		{
			return;
		}

		char keyBuffer[256]{};
		char valueBuffer[256]{};
		for (uint32_t propIndex = 0U; propIndex < propertyCount; ++propIndex)
		{
			const ModwinResult res = m_Engine->get_map_object_property_at(
				m_Engine->engine_context,
				objectIndex,
				propIndex,
				keyBuffer,
				static_cast<uint32_t>(sizeof(keyBuffer)),
				valueBuffer,
				static_cast<uint32_t>(sizeof(valueBuffer)));

			if (res == MODWIN_RESULT_OK)
			{
				outProperties.emplace(keyBuffer, valueBuffer);
			}
			else if (m_Engine->log != nullptr)
			{
				m_Engine->log(m_Engine->engine_context, MODWIN_LOG_WARNING,
					"Failed to read map object property.");
			}
		}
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
