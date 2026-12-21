#ifndef MODWIN_ENGINE_SAVEDENTITYSTATE_H
#define MODWIN_ENGINE_SAVEDENTITYSTATE_H
#include "modwin/abi/ModwinGameApi.h"
#include <string>

namespace Modwin
{
	struct SavedEntityState
	{
		int mapObjectId = 0;
		int windupFrames = 0;
		std::string type;
		std::string name;
		ModwinVec2 position{};
		ModwinVec2 size{};
		std::string textureId;
		std::string sfxId;
		std::string weaponType;
		int hp = 0;
		bool alive = true;
	};
}

#endif //MODWIN_ENGINE_SAVEDENTITYSTATE_H
