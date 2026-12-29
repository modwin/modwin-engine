#include "game/Weapon.h"

#include <cmath>
#include "game/ProjectileSprite.h"

namespace Modwin
{
	const WeaponSpec& GetWeaponSpec(WeaponType type) noexcept
	{
		static constexpr WeaponSpec kNone{};
		static constexpr WeaponSpec kSword{
			"longsword", "player_slash", "sword_miss", "sword_hit_entity", "sword_hit_object", 2, 4, 6, 70,
			{ 192.0F, 192.0F }, { -64.0F, -64.0F }, 38.0F, 40.0F, false, 2
		};
		static constexpr WeaponSpec kSpear{
			"spear", "player_thrust", "spear_miss", "spear_hit", "sword_hit_object", 3, 5, 8, 65,
			{ 64.0F, 64.0F }, { 0.0F, 0.0F }, 64.0F, 24.0F, false, 3
		};
		static constexpr WeaponSpec kBow{
			"bow", "player_bow", "bow_attack_1", "bow_hit", "", 4, 9, 13, 55,
			{ 64.0F, 64.0F }, { 0.0F, 0.0F }, 0.0F, 0.0F, true, 1
		};

		switch (type)
		{
		case WeaponType::Sword: return kSword;
		case WeaponType::Spear: return kSpear;
		case WeaponType::Bow: return kBow;
		default: return kNone;
		}
	}

	void Weapon::Equip(WeaponType type, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle)
	{
		if (type == m_Type)
		{
			return;
		}
		Cancel(engine, playerHandle);
		m_Type = type;
	}

	bool Weapon::TryAttack(
		const ModwinEngineApi& engine,
		ModwinEntityHandle playerHandle,
		ModwinVec2 playerPos,
		uint32_t facingRow)
	{
		if (engine.set_entity_texture == nullptr || m_Type == WeaponType::None || IsAttacking() || playerHandle ==
		    MODWIN_INVALID_ENTITY_HANDLE)
		{
			return false;
		}
		ModwinResult result = MODWIN_RESULT_OK;
		const auto& spec = GetWeaponSpec(m_Type);

		if (engine.set_entity_texture(engine.engine_context, playerHandle, spec.playerTexture) != MODWIN_RESULT_OK)
		{
			return false;
		}
		m_SwingHasHit = false;
		m_ProjectileSpawned = false;
		m_HasPendingProjectile = false;
		m_PendingProjectile = {};
		m_AttackStartPos = playerPos;
		m_AttackFacingRow = facingRow;

		ModwinEntityCreateInfo createInfo{};
		createInfo.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCreateInfo));
		createInfo.flags = 0U;
		createInfo.position = {
			playerPos.x + spec.visualOffset.x,
			playerPos.y + spec.visualOffset.y
		};
		createInfo.sprite_size = spec.spriteSize;
		createInfo.flip_mode = MODWIN_FLIP_NONE;
		createInfo.texture_id = spec.weaponTexture;

		const ModwinEntityHandle weaponHandle =
				engine.create_entity(engine.engine_context, &createInfo);
		if (weaponHandle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			result = engine.set_entity_texture(engine.engine_context, playerHandle, "player");
			return false;
		}
		m_OverlayHandle = weaponHandle;

		ModwinEntityCommand commands[2]{};

		commands[0].struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		commands[0].type = MODWIN_COMMAND_SET_ANIMATION;
		commands[0].entity = playerHandle;
		commands[0].data0 = facingRow;
		commands[0].data1 = spec.frameCount;
		commands[0].data2 = spec.frameDurationMs;

		commands[1].struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		commands[1].type = MODWIN_COMMAND_SET_ANIMATION;
		commands[1].entity = weaponHandle;
		commands[1].data0 = facingRow;
		commands[1].data1 = spec.frameCount;
		commands[1].data2 = spec.frameDurationMs;
		m_Damage = spec.damage;

		result = engine.submit_entity_commands(
			engine.engine_context, commands, 2U);

		if (result != MODWIN_RESULT_OK)
		{
			engine.destroy_entity(engine.engine_context, weaponHandle);
			m_OverlayHandle = MODWIN_INVALID_ENTITY_HANDLE;
			engine.set_entity_texture(engine.engine_context, playerHandle, "player");
			return false;
		}

		m_AttackTimer = static_cast<float>(spec.frameCount * spec.frameDurationMs) / 1000.0F;
		if (engine.play_sfx != nullptr && spec.attackSfxId != nullptr && spec.attackSfxId[0] != '\0')
		{
			engine.play_sfx(engine.engine_context, spec.attackSfxId, 0.8F);
		}

		return true;
	}

	bool Weapon::ConsumePendingProjectile(ProjectileSpawnInfo& outSpawnInfo) noexcept
	{
		if (!m_HasPendingProjectile)
		{
			return false;
		}
		outSpawnInfo = m_PendingProjectile;
		m_PendingProjectile = {};
		m_HasPendingProjectile = false;
		return true;
	}

	bool Weapon::IsActiveFrame() const noexcept
	{
		if (!IsAttacking()) return false;

		const auto& spec = GetWeaponSpec(m_Type);
		const float frameSeconds = static_cast<float>(spec.frameDurationMs) / 1000.0F;
		const float totalSeconds = static_cast<float>(spec.frameCount) * frameSeconds;
		const float elapsedSeconds = totalSeconds - m_AttackTimer;
		const float activeStart = static_cast<float>(spec.windupFrames) * frameSeconds;
		const float activeEnd = static_cast<float>(spec.windupFrames + spec.activeFrames) * frameSeconds;

		return IsAttacking() && elapsedSeconds >= activeStart && elapsedSeconds < activeEnd && !m_SwingHasHit;
	}

	bool Weapon::GetHitbox(const ModwinRect& attackerBounds, ModwinRect& outHitbox) const noexcept
	{
		if (!IsActiveFrame())
		{
			return false;
		}

		const auto& spec = GetWeaponSpec(m_Type);
		if (spec.isRanged || !std::isfinite(spec.reach) || !std::isfinite(spec.hitWidth) ||
		    spec.reach <= 0.0F || spec.hitWidth <= 0.0F ||
		    !std::isfinite(attackerBounds.minimum.x) || !std::isfinite(attackerBounds.minimum.y) ||
		    !std::isfinite(attackerBounds.maximum.x) || !std::isfinite(attackerBounds.maximum.y) ||
		    attackerBounds.minimum.x >= attackerBounds.maximum.x ||
		    attackerBounds.minimum.y >= attackerBounds.maximum.y)
		{
			return false;
		}

		const float halfWidth = spec.hitWidth * 0.5F;
		const float centerX = (attackerBounds.minimum.x + attackerBounds.maximum.x) * 0.5F;
		const float centerY = (attackerBounds.minimum.y + attackerBounds.maximum.y) * 0.5F;
		ModwinRect hitbox{};
		switch (m_AttackFacingRow)
		{
		case 0U:
			hitbox.minimum = { centerX - halfWidth, attackerBounds.minimum.y - spec.reach };
			hitbox.maximum = { centerX + halfWidth, attackerBounds.minimum.y };
			break;
		case 1U:
			hitbox.minimum = { attackerBounds.minimum.x - spec.reach, centerY - halfWidth };
			hitbox.maximum = { attackerBounds.minimum.x, centerY + halfWidth };
			break;
		case 2U:
			hitbox.minimum = { centerX - halfWidth, attackerBounds.maximum.y };
			hitbox.maximum = { centerX + halfWidth, attackerBounds.maximum.y + spec.reach };
			break;
		case 3U:
			hitbox.minimum = { attackerBounds.maximum.x, centerY - halfWidth };
			hitbox.maximum = { attackerBounds.maximum.x + spec.reach, centerY + halfWidth };
			break;
		default:
			return false;
		}

		if (!std::isfinite(hitbox.minimum.x) || !std::isfinite(hitbox.minimum.y) ||
		    !std::isfinite(hitbox.maximum.x) || !std::isfinite(hitbox.maximum.y) ||
		    hitbox.minimum.x >= hitbox.maximum.x || hitbox.minimum.y >= hitbox.maximum.y)
		{
			return false;
		}

		outHitbox = hitbox;
		return true;
	}

	bool Weapon::RegisterHit(const ModwinEngineApi& engine) noexcept
	{
		if (!IsActiveFrame())
		{
			return false;
		}

		m_SwingHasHit = true;
		const auto& spec = GetWeaponSpec(m_Type);
		if (engine.play_sfx != nullptr && spec.hitEnemySfxId != nullptr && spec.hitEnemySfxId[0] != '\0')
		{
			engine.play_sfx(engine.engine_context, spec.hitEnemySfxId, 0.8F);
		}
		return true;
	}

	void Weapon::Cancel(const ModwinEngineApi& engine, ModwinEntityHandle playerHandle)
	{
		m_AttackTimer = 0.0F;
		if (m_OverlayHandle != MODWIN_INVALID_ENTITY_HANDLE)
		{
			engine.destroy_entity(engine.engine_context, m_OverlayHandle);
			m_OverlayHandle = MODWIN_INVALID_ENTITY_HANDLE;
		}
		if (playerHandle != MODWIN_INVALID_ENTITY_HANDLE && engine.set_entity_texture)
		{
			engine.set_entity_texture(engine.engine_context, playerHandle, "player");
		}
		m_SwingHasHit = false;
		m_ProjectileSpawned = false;
		m_HasPendingProjectile = false;
		m_PendingProjectile = {};
	}

	void Weapon::Update(float deltaSeconds, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle)
	{
		if (!IsAttacking()) return;
		m_AttackTimer -= deltaSeconds;
		if (m_AttackTimer <= 0.0F)
		{
			Cancel(engine, playerHandle);
			return;
		}

		const auto& spec = GetWeaponSpec(m_Type);
		if (spec.isRanged && !m_ProjectileSpawned && m_Type == WeaponType::Bow)
		{
			const float frameSeconds = static_cast<float>(spec.frameDurationMs) / 1000.0F;
			const float totalSeconds = static_cast<float>(spec.frameCount) * frameSeconds;
			const float elapsedSeconds = totalSeconds - m_AttackTimer;
			const float releaseSeconds = static_cast<float>(spec.windupFrames) * frameSeconds;

			if (elapsedSeconds >= releaseSeconds)
			{
				m_PendingProjectile = ProjectileSpawnInfo{
					ProjectileType::Arrow,
					m_AttackStartPos,
					FacingRowToDirection(m_AttackFacingRow),
					playerHandle,
					Faction::Friendly,
					spec.damage
				};
				m_HasPendingProjectile = true;
				m_ProjectileSpawned = true;
			}
		}
	}
}
