#include "GameTimeConstants.h"
#include "SpellFlock.h"
#include "SpellFlockFlying.h"
#include "SpellFlockGround.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Alignment.h"
#include "ControlHand.h"
#include "Game.h"
#include "Interface.h"
#include "DefensiveShield.h"
#include "ContainerInfo.h"
#include "Flock.h"
#include "InterfaceStatus.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicFlockGroundInfo.h"
#include "Object.h"
#include "Player.h"
#include "PSysProcessInfo.h"
#include "SpellEventInfo.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <windows.h>                               /* For max */

Spell* GMagicFlockFlyingInfo::AllocSpell(GameThing* caster) const
{
	return NEW(52) SpellFlockFlying(GetMagicType(), caster);
}

Spell* GMagicFlockGroundInfo::AllocSpell(GameThing* caster) const
{
	return NEW(79) SpellFlockGround(GetMagicType(), caster);
}

SpellFlock::SpellFlock(MAGIC_TYPE type, GameThing* creator) : SpellWithObjects(type, creator)
{
	SetToZero();
}

void SpellFlock::SetToZero()
{
	MagicFlock = NULL;
	NumCreated = 0;
	CreateProgress = 0.0f;
	field_0x10c = 0;
	CastPos.SetWholeX(0);
	CastPos.SetWholeZ(0);
	CastPos.SetAltitude(0.0f);
}

float SpellFlock::CalculateCostToMaintain()
{
	GMagicEffectInfo* info = GetMagicEffectInfo();
	return (float)Objects.count * info->MaintainCostPerObject + info->MaintainCostBase;
}

void SpellFlock::CloseDown()
{
	SpellWithObjects::CloseDown();
}

uint32_t SpellFlock::Process()
{
	if (!ClosedDown)
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			Object*          object = node->payload;
			LHPoint          position = object->Pos.GetLHPoint();
			LHPoint          previousPosition = object->coords.GetLHPoint();
			DefensiveShield* shield =
				TDefensiveShields::HasCrossedIntoMagicalShield(previousPosition, position, object->GetRadius());
			if (shield != NULL)
			{
				SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, position);
				info.Target = shield->GetOwnerSpell();
				if (!SpellEvent(info))
				{
					object->SetDying();
				}
				shield->SetHitPoint(position);
			}
		}
	}
	uint32_t result = SpellWithObjects::Process();
	if (MagicFlock != NULL)
	{
		if (MagicFlock->IsAvailable() != true)
		{
			MagicFlock = NULL;
			return result;
		}
		Living* last = MagicFlock->Members.GetLast();
		if (last != NULL)
		{
			MagicFlock->Pos = last->Pos;
		}
	}
	return result;
}

bool SpellFlock::NeedsContinualPackets(GInterfaceStatus* interface_status)
{
	if (NumCreated < GetNumberToCreate() && IsHumanPlayerCasting() && interface_status->GetPlayer() == GetPlayer())
	{
		return true;
	}
	return Spell::NeedsContinualPackets(interface_status);
}

int SpellFlock::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                            const PSysProcessInfo& process_info)
{
	GLandscape::ConvertLHPointToMapCoord(process_info.GesturePosition, CastPos);
	MagicFlock = NEW(144)
		Flock(pos, (const GFlockInfo*)&GContainerInfo::Definitions[CONTAINER_INFO_FLOCK], GetPlayer(), FLOCK_MAGIC);
	MagicFlock->FlockDistance = MagicFlock->DomainRadius;
	return Spell::InitWithPos(creator, pos, cast_data, process_info);
}

PARTICLE_TYPE SpellFlockFlying::GetParticleType()
{
	return (PARTICLE_TYPE)(PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD +
	                       (GetPlayer()->GetAlignment()->GetValue() <
	                        ((GMagicFlockFlyingInfo*)GetMagicInfo())->EvilAlignmentLimit));
}

int SpellFlockFlying::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                  const PSysProcessInfo& process_info)
{
	GetMagicInfo();
	int      result = SpellFlock::InitWithPos(creator, pos, cast_data, process_info);
	bool32_t evil =
		GetPlayer()->GetAlignment()->GetValue() < ((GMagicFlockFlyingInfo*)GetMagicInfo())->EvilAlignmentLimit;
	if (NetUnsafeIsMyInterfaceCasting())
	{
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(pos, position);
		Particles =
			GJPSysInterface::Create(NULL, (PARTICLE_TYPE)(PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD + evil), position,
		                            LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		if (Particles != NULL)
		{
			Particles->SetPlayer(GetPlayer());
		}
	}
	return result;
}

void SpellFlockFlying::Draw()
{
	if (Particles != NULL)
	{
		int timeInc = max(LH3DTech::GetGameTimeInc(), 1);
		Particles->SetMagnitude(GGame::g_game->MyInterface()->GetRenderHand()->GetDistanceScale());
		PSysProcessInfo info;
		if (Particles->Process(info, timeInc) == 5)
		{
			delete Particles;
			Particles = NULL;
		}
		else
		{
			Particles->Draw(1.0f, true);
		}
	}
	Spell::Draw();
}

int SpellFlockFlying::GetNumberToCreate()
{
	float count = (float)((GMagicFlockFlyingInfo*)GetMagicInfo())->NumberToCreate;
	return FloatToInt(GetTribalPower() * count);
}

float SpellFlockFlying::GetNumToEmitPerSecond()
{
	return 12.0f;
}

float SpellFlockGround::GetNumToEmitPerSecond()
{
	return 12.0f;
}

float SpellFlockFlying::GetDistanceToTravel()
{
	return ((GMagicFlockFlyingInfo*)GetMagicInfo())->DistanceToTravel;
}

float SpellFlockGround::GetDistanceToTravel()
{
	return ((GMagicFlockGroundInfo*)GetMagicInfo())->DistanceToTravel;
}

float SpellFlockFlying::GetAngleVariation()
{
	return 2.0f;
}

float SpellFlockGround::GetAngleVariation()
{
	return 2.0f;
}

SpellFlockFlying::SpellFlockFlying(MAGIC_TYPE type, GameThing* creator) : SpellFlock(type, creator)
{
	SetToZero();
}

SpellFlockFlying::~SpellFlockFlying()
{
	if (Particles != NULL)
	{
		delete Particles;
		Particles = NULL;
	}
}

void SpellFlockFlying::SetToZero()
{
	Particles = NULL;
	field_0x114 = 0;
	field_0x118 = 0;
	field_0x11c = 0;
}

SpellFlockGround::SpellFlockGround(MAGIC_TYPE type, GameThing* creator) : SpellFlock(type, creator)
{
	SetToZero();
}

PARTICLE_TYPE SpellFlockGround::GetParticleType()
{
	return PARTICLE_TYPE_FLOCK_GROUND_DUST;
}

int SpellFlockGround::GetNumberToCreate()
{
	float count = (float)((GMagicFlockGroundInfo*)GetMagicInfo())->NumberToCreate;
	return FloatToInt(GetTribalPower() * count);
}

int SpellFlockGround::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                  const PSysProcessInfo& process_info)
{
	int result = SpellFlock::InitWithPos(creator, pos, cast_data, process_info);
	GetMagicInfo();
	return result;
}

bool32_t SpellFlock::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadPtr((GameThing**)&MagicFlock);
		file.ReadIt(NumCreated);
		file.ReadIt(CreateProgress);
		file.ReadIt(CastPos);
		file.ReadIt(field_0x10c);
		return true;
	}
	return false;
}

bool32_t SpellFlock::Save(GameOSFile& file)
{
	if (SpellWithObjects::Save(file))
	{
		file.WritePtr(MagicFlock);
		file.WriteIt(NumCreated);
		file.WriteIt(CreateProgress);
		file.WriteIt(CastPos);
		file.WriteIt(field_0x10c);
		return true;
	}
	return false;
}

bool32_t SpellFlockFlying::Load(GameOSFile& file)
{
	if (SpellFlock::Load(file))
	{
		file.ReadIt(field_0x114);
		file.ReadIt(field_0x118);
		file.ReadIt(field_0x11c);
		return true;
	}
	return false;
}

bool32_t SpellFlockFlying::Save(GameOSFile& file)
{
	if (SpellFlock::Save(file))
	{
		file.WriteIt(field_0x114);
		file.WriteIt(field_0x118);
		file.WriteIt(field_0x11c);
		return true;
	}
	return false;
}

bool32_t SpellFlockGround::Load(GameOSFile& file)
{
	return SpellFlock::Load(file) != false;
}

bool32_t SpellFlockGround::Save(GameOSFile& file)
{
	return SpellFlock::Save(file) != false;
}
