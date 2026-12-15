#ifndef MODWIN_ENGINE_NPCSPRITE_H
#define MODWIN_ENGINE_NPCSPRITE_H
#include "Sprite.h"

namespace Modwin
{
	class EnemySprite : public Sprite
	{
		public:
			EnemySprite(const ModwinEngineApi& engine_context, const SavedEntityState& state) : Sprite(), m_SpawnPoint()
			{
			}

			static std::unique_ptr<EnemySprite> Create(const ModwinEngineApi& engine, const SavedEntityState& state)
			{
				ModwinEntityCreateInfo info{};
				info.struct_size = sizeof(info);
				info.position = state.position;
				info.texture_id = state.textureId.c_str();

				const auto handle = engine.create_entity(engine.engine_context, &info);
				if (handle == MODWIN_INVALID_ENTITY_HANDLE)
					return {};

				return std::make_unique<EnemySprite>(engine, state);
			}

			virtual void Update(float deltaSeconds, const ModwinEngineApi& engine)
			{
			}

		private:
			Vector2D m_SpawnPoint;
	};
}
#endif //MODWIN_ENGINE_NPCSPRITE_H
