#include <game/CollectibleSprite.h>

namespace Modwin
{
	CollectibleSprite::CollectibleSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index) : Sprite(SpriteType::Collectible, index),
		                                                    m_SpawnPoint(def.authoredPosition.x, def.authoredPosition.y)
	{
		const std::string textureId = GetProperty(def, "texture");
		if (textureId.empty())
		{
			return;
		}

		ModwinEntityCreateInfo info{};
		info.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCreateInfo));
		info.flags = 0U;
		info.position = state.position;
		info.sprite_size = (def.size.x > 0.0F && def.size.y > 0.0F) ? def.size : ModwinVec2{ 32.0F, 32.0F };
		info.flip_mode = MODWIN_FLIP_NONE;
		info.texture_id = textureId.c_str();
		info.collision_offset = { 0.0F, 0.0F };
		info.collision_size = info.sprite_size;

		const ModwinEntityHandle handle = engine.create_entity(engine.engine_context, &info);
		if (handle != MODWIN_INVALID_ENTITY_HANDLE)
		{
			SetHandle(handle);
		}
	}

	void CollectibleSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
