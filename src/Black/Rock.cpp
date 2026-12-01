#include "GameTimeConstants.h"
#include "Rock.h"

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */

#include "Audio.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "MobileStaticInfo.h"
#include "ObjectInfo.h"
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PhysicsObject.h"
#include "Player.h"

Rock::Rock(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, GPlayer* owner, float y_angle,
           float scale)
	: MobileStatic(coords, info, parent, y_angle, scale)
{
	player = owner;
	if (player == NULL)
	{
		player = GGame::g_game->GetNeutralPlayer();
	}
	field_0x88 = 0;
	field_0x8c = -1.0f;
}

GPlayer* Rock::GetPlayer()
{
	return player;
}

RESOURCE_TYPE Rock::GetResourceType()
{
	return RESOURCE_TYPE_WOOD;
}

SCRIPT_OBJECT_TYPE Rock::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_ROCK;
}

PHYSICS_CONSTANTS_TYPE Rock::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ROCK;
}

#ifndef VERSION_BW1WCI
Object* Rock::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	return Fixed::EndPhysics(physics_object, insert_back_into_map);
}
#endif

void Rock::PhysicsEditorCreate(int type)
{
	LHPoint        zero(0.0f, 0.0f, 0.0f);
	PhysicsObject* physicsObject = InitialisePhysics(zero, zero, NULL, true, NULL).Physics;
	if (physicsObject != NULL)
	{
		if (type == 0)
		{
			physicsObject->Physics.AdjustToGroundLevel(false, true);
		}
		PhysicsObject::RaiseUntilNotIntersecting(&physicsObject);
	}
}

bool32_t Rock::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		WRITE_IT(file, field_0x88);
		WRITE_IT(file, field_0x8c);
		file.WritePtr(player);
		return true;
	}
	return false;
}

bool32_t Rock::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadIt(field_0x88);
		file.ReadIt(field_0x8c);
		file.ReadPtr(reinterpret_cast<GameThing**>(&player));
		return true;
	}
	return false;
}

void Rock::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	float   impact = physics_object->ImpactDamage / (physics_object->Physics.Mass * OBJECT_GRAVITY);
	Object* hitter = physics_object->GetGameObjectWhoHitMe();
	if (impact > ROCK_MIN_IMPACT && GetHeight() > ROCK_MIN_TAP_HEIGHT && (hitter == NULL || !hitter->IsRock()))
	{
		float damage = (impact - ROCK_MIN_IMPACT) * ROCK_IMPACT_DAMAGE;
		SetLife(GetLife() - damage);
		if (GetLife() < ROCK_SPLIT_LIFE)
		{
			SplitInTwo();
		}
	}
}

bool32_t Rock::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (IsRock() && Get2DRadius() > ROCK_MAX_HAND_RADIUS)
	{
		return false;
	}
	return true;
}

bool32_t Rock::CanBeThrownByPlayer()
{
	return Get2DRadius() <= ROCK_MAX_HAND_RADIUS;
}

int Rock::GetDefaultResource()
{
	return (int)(GetScale() * GetInfo()->WoodValue);
}

uint32_t Rock::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	uint32_t held = GetResource(type);
	if (held <= amount)
	{
		ToBeDeleted(false);
		return held;
	}
	float new_scale = (float)(held - amount) / GetInfo()->WoodValue;
	Pos.altitude = Pos.GetAltitude() * new_scale / GetScale();
	SetScale(new_scale);
	return amount;
}

uint32_t Rock::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                           const MapCoords* coords, int from_other_player)
{
	if (GetResourceType() != type)
	{
		return 0;
	}
	uint32_t before = GetDefaultResource();
	float    scale = (float)(before + amount) / GetInfo()->WoodValue;
	scale = min(scale, ((const GMobileStaticInfo*)info)->MaxScale);
	SetScale(scale);
	return GetDefaultResource() - before;
}

uint32_t Rock::InterfaceValidToTap(GInterfaceStatus* status)
{
	return GetHeight() > ROCK_MIN_TAP_HEIGHT;
}

uint32_t Rock::InterfaceTap(GInterfaceStatus* status)
{
	static int tapSample;
	SplitInTwo();
	LHPoint              pos = status->GetHandPos();
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_ROCKTAP_01 + tapSample;
	if (++tapSample == LH_SAMPLE_G_ROCKTAP_04 - LH_SAMPLE_G_ROCKTAP_01 + 1)
	{
		tapSample = 0;
	}
	options.AttachedObject = this;
	options.Positional = true;
	options.XPos = pos.x;
	options.YPos = pos.y;
	options.ZPos = pos.z;
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	if (status->GetPlayer() != NULL)
	{
		status->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_TO_PLAY, 0.5f, Pos);
	}
	return 1;
}

uint32_t Rock::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}

bool32_t Rock::CanBePickedUpByCreature(Creature* creature)
{
	return Object::CanBePickedUpByCreature(creature);
}
