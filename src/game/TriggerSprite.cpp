#include <game/TriggerSprite.h>

namespace Modwin
{
	TriggerSprite::TriggerSprite(const ModwinEngineApi& engine, const MapEntityDefinition& def,
		const SavedEntityState& state, std::size_t index) : Sprite(SpriteType::Trigger, index),
		                                                    m_Bounds{
			                                                    def.authoredPosition,
			                                                    {
				                                                    def.authoredPosition.x + def.size.x,
				                                                    def.authoredPosition.y + def.size.y
			                                                    }
		                                                    }, m_Activated(state.activated),
		                                                    m_TextId(GetProperty(def, "text")),
		                                                    m_SfxId(GetProperty(def, "sfx"))
	{
		const std::string textureId = GetProperty(def, "texture");
		if (textureId.empty())
		{
			return;
		}
	}

	void TriggerSprite::Update(float deltaSeconds, const ModwinEngineApi& engine)
	{
	}
}
