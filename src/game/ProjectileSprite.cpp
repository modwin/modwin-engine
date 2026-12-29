#include "game/ProjectileSprite.h"
#include "game/ModwinVec2Math.h"

namespace Modwin
{
	const ProjectileSpec& GetProjectileSpec(ProjectileType projectileType) noexcept
	{
		static constexpr ProjectileSpec kNone = {};
		static constexpr ProjectileSpec kArrow = {};
		static constexpr ProjectileSpec kLootDrop = {};
		static constexpr ProjectileSpec kBow = {};
		static constexpr ProjectileSpec kSpell = {};

		switch (projectileType)
		{
		case ProjectileType::Arrow: return kArrow;
		case ProjectileType::LootDrop: return kLootDrop;
		case ProjectileType::Spell: return kSpell;
		default: return kNone;
		}
	}

	ProjectileSprite::ProjectileSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		ModwinEntityHandle instigator) : Sprite(SpriteType::Projectile, kUnsavedIndex),
		                                 m_Instigator(instigator)
	{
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
