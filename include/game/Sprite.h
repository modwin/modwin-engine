#ifndef MODWIN_ENGINE_SPRITE_H
#define MODWIN_ENGINE_SPRITE_H
#include "SavedEntityState.h"
#include "modwin/abi/ModwinGameApi.h"

namespace Modwin
{
	enum class SpriteType
	{
		Player,
		Collectible,
		Hazard,
		Enemy,
		Trigger,
		Projectile
	};

	class Sprite
	{
		public:
			virtual ~Sprite() = default;

			Sprite(const Sprite&) = delete;

			Sprite& operator=(const Sprite&) = delete;

			virtual void Update(float deltaSeconds, const ModwinEngineApi& engine) = 0;

			[[nodiscard]] SpriteType GetType() const noexcept { return m_Type; }
			[[nodiscard]] ModwinEntityHandle GetHandle() const noexcept { return m_Handle; }
			[[nodiscard]] bool IsPendingDestroy() const noexcept { return m_PendingDestroy; }
			static constexpr size_t kUnsavedIndex = static_cast<size_t>(-1);

			virtual void SaveState(const ModwinEngineApi& engine, SavedEntityState& outState) const
			{
				outState.alive = !m_PendingDestroy;
				if (outState.alive && m_Handle != MODWIN_INVALID_ENTITY_HANDLE)
				{
					engine.get_entity_position(engine.engine_context, m_Handle, &outState.position);
				}
			}

			[[nodiscard]] size_t GetSavedStateIndex() const noexcept { return m_SavedStateIndex; }

			static ModwinEntityCommand MakeKinematicCommand(ModwinEntityHandle entity, float x, float y) noexcept;

			static ModwinEntityCommand MakeAnimationCommand(
				ModwinEntityHandle entity, uint32_t row, uint32_t frames, uint32_t durationMs) noexcept;

			static ModwinEntityCommand MakeRotationCommand(
				ModwinEntityHandle entity, float angleDegrees) noexcept;

		private:
			SpriteType m_Type;

			bool m_PendingDestroy = false;
			ModwinEntityHandle m_Handle = MODWIN_INVALID_ENTITY_HANDLE;
			size_t m_SavedStateIndex;

		protected:
			Sprite(SpriteType type, size_t savedStateIndex = kUnsavedIndex) : m_Type(type),
			                                                                  m_SavedStateIndex(savedStateIndex)
			{
			}

			void MarkDestroy() { m_PendingDestroy = true; }
			void SetHandle(const ModwinEntityHandle handle) { m_Handle = handle; }
	};
}
#endif //MODWIN_ENGINE_SPRITE_H
