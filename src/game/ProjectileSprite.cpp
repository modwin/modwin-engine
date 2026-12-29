#include "game/ProjectileSprite.h"
#include "game/ModwinVec2Math.h"

namespace Modwin
{
	const ProjectileSpec& GetProjectileSpec(ProjectileType projectileType) noexcept
	{
		static constexpr ProjectileSpec kNone = {};
		static constexpr ProjectileSpec kArrow = {
			"arrow", "arrow_attack", "arrow_hit", "arrow_hit", 320.0F, 300.0F,
			{ 16.0F, 16.0F }, { 8.0F, 8.0F }, { 16.0F, 16.0F }, 1, 80,
			2, ProjectileSpec::ProjectileImpact::DamageAndDestroy
		};
		static constexpr ProjectileSpec kLootDrop = {};
		static constexpr ProjectileSpec kSpell = {};

		switch (projectileType)
		{
		case ProjectileType::Arrow: return kArrow;
		case ProjectileType::LootDrop: return kLootDrop;
		case ProjectileType::Spell: return kSpell;
		default: return kNone;
		}
	}

	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const ProjectileSpawnInfo& pSpawnInfo,
		ModwinEntityHandle instigator) : Sprite(SpriteType::Projectile, kUnsavedIndex),
		                                 m_Instigator(instigator)
	{
		ProjectileSpec spec = GetProjectileSpec(pSpawnInfo.type);
		ModwinEntityCreateInfo info{
			sizeof(ModwinEntityCreateInfo), MODWIN_ENTITY_HAS_KINEMATIC_BODY, pSpawnInfo.position, spec.spriteSize,
			spec.speed, spec.speed, 1600.0F, MODWIN_FLIP_NONE, spec.textureId, spec.collisionOffset, spec.collisionSize
		};
		const ModwinEntityHandle handle = engine.create_entity(engine.engine_context, &info);
		if (handle == MODWIN_INVALID_ENTITY_HANDLE)
		{
			if (engine.log != nullptr)
			{
				const std::string msg = "Error creating ProjectileSprite.";
				engine.log(engine.engine_context, MODWIN_LOG_ERROR, msg.c_str());
			}
			return;
		}

	}

	void ProjectileSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
		const ModwinEntityHandle handle = GetHandle();
		if (handle == MODWIN_INVALID_ENTITY_HANDLE || engine.get_entity_position == nullptr)
		{
			return;
		}

		if (m_HasLanded || m_DistanceTraveled >= m_Spec.maxDistance)
		{
			MarkDestroy();
			return;
		}

		if (!m_HasLanded && m_DistanceTraveled < m_Spec.maxDistance)
		{
			m_Position += m_Direction * m_Spec.speed * deltaSeconds;
		}

		if (m_DistanceTraveled >= m_Spec.maxDistance)
		{
			m_HasLanded = true;
			MarkDestroy();
		}
	}
}
