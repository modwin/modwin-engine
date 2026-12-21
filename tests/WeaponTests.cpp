#include "game/Weapon.h"

#include <iostream>
#include <string>
#include <vector>

namespace
{
	struct FakeEngine
	{
		ModwinEntityHandle nextHandle = 2U;
		std::vector<std::string> playedSounds;
	};

	ModwinEntityHandle MODWIN_ABI_CALL CreateEntity(
		void* context, const ModwinEntityCreateInfo* createInfo)
	{
		if (context == nullptr || createInfo == nullptr)
		{
			return MODWIN_INVALID_ENTITY_HANDLE;
		}
		return static_cast<FakeEngine*>(context)->nextHandle++;
	}

	ModwinResult MODWIN_ABI_CALL DestroyEntity(void*, ModwinEntityHandle)
	{
		return MODWIN_RESULT_OK;
	}

	ModwinResult MODWIN_ABI_CALL SetEntityTexture(void*, ModwinEntityHandle, const char*)
	{
		return MODWIN_RESULT_OK;
	}

	ModwinResult MODWIN_ABI_CALL SubmitCommands(
		void*, const ModwinEntityCommand* commands, uint32_t commandCount)
	{
		return commands != nullptr && commandCount == 2U ? MODWIN_RESULT_OK : MODWIN_RESULT_INVALID_ARGUMENT;
	}

	ModwinResult MODWIN_ABI_CALL PlaySfx(void* context, const char* soundId, float)
	{
		if (context == nullptr || soundId == nullptr)
		{
			return MODWIN_RESULT_INVALID_ARGUMENT;
		}
		static_cast<FakeEngine*>(context)->playedSounds.emplace_back(soundId);
		return MODWIN_RESULT_OK;
	}

	bool Check(bool condition, const char* message)
	{
		if (!condition)
		{
			std::cerr << "FAILED: " << message << '\n';
		}
		return condition;
	}

	bool NearlyEqual(float left, float right)
	{
		return left > right - 0.001F && left < right + 0.001F;
	}
}

int main()
{
	FakeEngine fakeEngine;
	ModwinEngineApi engine{};
	engine.engine_context = &fakeEngine;
	engine.create_entity = &CreateEntity;
	engine.destroy_entity = &DestroyEntity;
	engine.set_entity_texture = &SetEntityTexture;
	engine.submit_entity_commands = &SubmitCommands;
	engine.play_sfx = &PlaySfx;

	Modwin::Weapon weapon(Modwin::WeaponType::Sword);
	bool passed = true;
	passed &= Check(weapon.TryAttack(engine, 1U, {10.0F, 20.0F}, 3U), "A sword attack should start.");
	passed &= Check(fakeEngine.playedSounds.size() == 1U && fakeEngine.playedSounds[0] == "sword_attack",
		"Starting a swing should play the attack sound.");

	ModwinRect playerBounds{{10.0F, 20.0F}, {34.0F, 44.0F}};
	ModwinRect attackHitbox{};
	passed &= Check(!weapon.GetHitbox(playerBounds, attackHitbox), "The hitbox should be inactive during windup.");
	weapon.Update(0.15F, engine, 1U);
	passed &= Check(weapon.GetHitbox(playerBounds, attackHitbox), "The hitbox should activate after the windup.");
	passed &= Check(
		NearlyEqual(attackHitbox.minimum.x, 34.0F) && NearlyEqual(attackHitbox.maximum.x, 86.0F) &&
		NearlyEqual(attackHitbox.minimum.y, 12.0F) && NearlyEqual(attackHitbox.maximum.y, 52.0F),
		"A right-facing hitbox should extend from the collider edge using reach and hit width.");

	passed &= Check(weapon.RegisterHit(engine), "The first active overlap should register a hit.");
	passed &= Check(!weapon.IsActiveFrame(), "A registered hit should close the hit window for this swing.");
	passed &= Check(!weapon.RegisterHit(engine), "A swing should not register a second hit.");
	passed &= Check(fakeEngine.playedSounds.size() == 2U && fakeEngine.playedSounds[1] == "sword_hit_entity",
		"The impact sound should play once when the hit is registered.");

	weapon.Update(0.3F, engine, 1U);
	passed &= Check(weapon.TryAttack(engine, 1U, {10.0F, 20.0F}, 1U), "A later swing should start after recovery.");
	passed &= Check(fakeEngine.playedSounds.size() == 3U && fakeEngine.playedSounds[2] == "sword_attack",
		"A new swing should reset hit state and play the attack sound, not the old impact sound.");
	weapon.Update(0.15F, engine, 1U);
	passed &= Check(weapon.GetHitbox(playerBounds, attackHitbox), "A later swing should have an active hitbox.");
	passed &= Check(
		NearlyEqual(attackHitbox.minimum.x, -42.0F) && NearlyEqual(attackHitbox.maximum.x, 10.0F),
		"A left-facing hitbox should extend outward from the collider's left edge.");

	Modwin::Weapon upwardWeapon(Modwin::WeaponType::Sword);
	passed &= Check(upwardWeapon.TryAttack(engine, 1U, {10.0F, 20.0F}, 0U), "An upward sword swing should start.");
	upwardWeapon.Update(0.15F, engine, 1U);
	passed &= Check(upwardWeapon.GetHitbox(playerBounds, attackHitbox), "An upward swing should have an active hitbox.");
	passed &= Check(
		NearlyEqual(attackHitbox.minimum.x, 2.0F) && NearlyEqual(attackHitbox.maximum.x, 42.0F) &&
		NearlyEqual(attackHitbox.minimum.y, -32.0F) && NearlyEqual(attackHitbox.maximum.y, 20.0F),
		"An upward hitbox should extend from the collider's top edge.");

	Modwin::Weapon downwardWeapon(Modwin::WeaponType::Sword);
	passed &= Check(downwardWeapon.TryAttack(engine, 1U, {10.0F, 20.0F}, 2U), "A downward sword swing should start.");
	downwardWeapon.Update(0.15F, engine, 1U);
	passed &= Check(downwardWeapon.GetHitbox(playerBounds, attackHitbox), "A downward swing should have an active hitbox.");
	passed &= Check(
		NearlyEqual(attackHitbox.minimum.x, 2.0F) && NearlyEqual(attackHitbox.maximum.x, 42.0F) &&
		NearlyEqual(attackHitbox.minimum.y, 44.0F) && NearlyEqual(attackHitbox.maximum.y, 96.0F),
		"A downward hitbox should extend from the collider's bottom edge.");

	Modwin::Weapon bow(Modwin::WeaponType::Bow);
	passed &= Check(bow.TryAttack(engine, 1U, {10.0F, 20.0F}, 3U), "A bow attack should start.");
	bow.Update(0.23F, engine, 1U);
	passed &= Check(!bow.GetHitbox(playerBounds, attackHitbox), "A ranged bow should not create a melee hitbox.");

	return passed ? 0 : 1;
}