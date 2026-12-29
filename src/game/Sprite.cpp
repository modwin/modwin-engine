#include "game/Sprite.h"

namespace Modwin
{
	ModwinEntityCommand Sprite::MakeKinematicCommand(ModwinEntityHandle entity, float x, float y) noexcept
	{
		ModwinEntityCommand cmd{};
		cmd.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		cmd.type = MODWIN_COMMAND_SET_KINEMATIC_INPUT;
		cmd.entity = entity;
		cmd.value0 = x;
		cmd.value1 = y;
		return cmd;
	}

	ModwinEntityCommand Sprite::MakeAnimationCommand(
		ModwinEntityHandle entity, uint32_t row, uint32_t frames, uint32_t durationMs) noexcept
	{
		ModwinEntityCommand cmd{};
		cmd.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		cmd.type = MODWIN_COMMAND_SET_ANIMATION;
		cmd.entity = entity;
		cmd.data0 = row;
		cmd.data1 = frames;
		cmd.data2 = durationMs;
		return cmd;
	}

	ModwinEntityCommand Sprite::MakeRotationCommand(
		ModwinEntityHandle entity, float angleDegrees) noexcept
	{
		ModwinEntityCommand cmd{};
		cmd.struct_size = static_cast<uint32_t>(sizeof(ModwinEntityCommand));
		cmd.type = MODWIN_COMMAND_SET_ROTATION;
		cmd.entity = entity;
		cmd.value0 = angleDegrees;
		return cmd;
	}
}
