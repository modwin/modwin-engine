#include "game/Weapon.h"


namespace Modwin
{
	const WeaponSpec& GetWeaponSpec(WeaponType type, bool hasHit) noexcept
	{
		const auto sfxId = hasHit ? "sword_hit_entity" : "sword_attack";
		static constexpr WeaponSpec kNone{};
		static WeaponSpec kSword{
			"longsword", "player_slash", sfxId, 2, 4, 6, 70, { 192.0F, 192.0F }, { -64.0F, -64.0F }, 52.0F, 40.0F,
			false
		};
		static const WeaponSpec kSpear{
			"spear", "player_thrust", sfxId, 3, 5, 8, 65, { 64.0F, 64.0F }, { 0.0F, 0.0F }, 64.0F, 24.0F, false
		};
		static const WeaponSpec kBow{
			"bow", "player_bow", sfxId, 4, 9, 13, 55, { 64.0F, 64.0F }, { 0.0F, 0.0F }, 0.0F, 0.0F, true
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
		const auto& spec = GetWeaponSpec(m_Type, m_SwingHasHit);

		if (engine.set_entity_texture(engine.engine_context, playerHandle, spec.playerTexture) != MODWIN_RESULT_OK)
		{
			return false;
		}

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
		m_ActiveFrames = spec.frameDurationMs * 2;
		commands[1].data2 = spec.frameDurationMs;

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
		if (engine.play_sfx != nullptr && spec.sfxId != nullptr && spec.sfxId[0] != '\0')
		{
			engine.play_sfx(engine.engine_context, spec.sfxId, 0.8F);
		}

		return true;
	}

	bool Weapon::IsActiveFrame() const noexcept
	{
		if (!IsAttacking()) return false;

		const auto& spec = GetWeaponSpec(m_Type, m_SwingHasHit);
		const float frameSeconds = static_cast<float>(spec.frameDurationMs) / 1000.0F;
		const float totalSeconds = static_cast<float>(spec.frameCount) * frameSeconds;
		const float elapsedSeconds = totalSeconds - m_AttackTimer;
		const float activeStart = static_cast<float>(spec.windupFrames) * frameSeconds;
		const float activeEnd = static_cast<float>(spec.windupFrames + spec.activeFrames) * frameSeconds;

		return IsAttacking() && elapsedSeconds >= activeStart && elapsedSeconds < activeEnd;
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
	}

	void Weapon::Update(float deltaSeconds, const ModwinEngineApi& engine, ModwinEntityHandle playerHandle)
	{
		if (!IsAttacking()) return;
		m_AttackTimer -= deltaSeconds;
		if (m_AttackTimer <= 0.0F) Cancel(engine, playerHandle);
	}
}
