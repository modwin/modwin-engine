#pragma once

#include "modwin/abi/ModwinGameApi.h"

inline ModwinVec2 operator*(ModwinVec2 vec, float scalar) noexcept
{
	return { vec.x * scalar, vec.y * scalar };
}

inline ModwinVec2 operator*(float scalar, ModwinVec2 vec) noexcept
{
	return vec * scalar;
}

inline ModwinVec2& operator+=(ModwinVec2& lhs, const ModwinVec2& rhs) noexcept
{
	lhs.x += rhs.x;
	lhs.y += rhs.y;
	return lhs;
}