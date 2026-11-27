static float unused;

#include "GameTimeConstants.h"
#include "SpellDispenser.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::GetGameTimeInc */
#include "AbodeInfo.h"                               /* For class GAbodeInfo */
#include "Game.h"                                    /* For class GGame */
#include "GameOSFile.h"                              /* For class GameOSFile */
#include "Interface.h"                               /* For GInterface::SendInvisibleDrawCollision */
#include "MagicInfo.h"                               /* For class GMagicInfo */
#include "OneOffSpellSeed.h"                         /* For class OneOffSpellSeed */
#include "ParticleContainer.h"                       /* For class GParticleContainer */
#include "Player.h"                                  /* For class GPlayer */
#include "PSysInterface.h"                           /* For class PSysInterface */
#include "PSysProcessInfo.h"                         /* For struct PSysProcessInfo */
#include "Setup.h"                                   /* For class GSetup */
#include "SpellSeedInfo.h"                           /* For class GSpellSeedInfo */
#include "Town.h"                                    /* For class Town */

SpellDispenser::SpellDispenser()
{
	SetToZero();
}

SpellDispenser::SpellDispenser(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
	: Abode(coords, info, GetTownFromTown(town), y_angle, scale, food, wood)
{
	SetToZero();
	unsigned long every = GetInfo()->TimeEachMobileObjectTakesToProduce;
	SetMagicTypeProduced(MAGIC_TYPE_NONE);
	SetProduceEvery(every);
}

void SpellDispenser::SetToZero()
{
	SpellSeed = NULL;
	ProduceCount = 0;
	DispensedMagicType = MAGIC_TYPE_NONE;
	Vortex = NULL;
}

void SpellDispenser::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(coords);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		LHPoint pos = coords.GetLHPoint();
		pos.y = LH3DIsland::GetAltitude(pos);
		Vortex = PSysInterface::Create(NULL, PARTICLE_TYPE_SPELLDISPENSER_VORTEX, pos, LHPoint(0.0f, 0.0f, 0.0f), 1.0f,
		                               PSysInterface::NET_GAME_TYPE_LOCAL);
		if (Vortex != NULL)
		{
			Vortex->SetPlayer(GetPlayer());
		}
	}
}

void SpellDispenser::ToBeDeleted(int delete_now)
{
	if (Vortex != NULL)
	{
		delete Vortex;
		Vortex = NULL;
	}
	Abode::ToBeDeleted(delete_now);
}

SpellDispenser* SpellDispenser::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                       float scale, float food, int wood)
{
	SpellDispenser* dispenser = NEW(71) SpellDispenser(coords, info, town, y_angle, scale, food, wood);
	if (dispenser != NULL)
	{
		dispenser->CallVirtualFunctionsForCreation(coords);
		dispenser->MakeFunctional();
	}
	return dispenser;
}

void SpellDispenser::Draw()
{
	static const float DrawCollisionRadiusScale = 1.5f;

	if (!IsDrawBuilding() || GetPercentForDrawBuilding() > 0.0f)
	{
		if (Vortex != NULL)
		{
			PSysProcessInfo processInfo;
			processInfo.Strength = 1.0f;
			Vortex->Process(processInfo, LH3DTech::GetGameTimeInc());
			Vortex->Draw(1.0f, true);
		}
		LHPoint pos = Pos.GetLHPoint();
		pos.y += GetHeight() * 0.8f;
		GInterface::SendInvisibleDrawCollision(this, &pos, Get2DRadius() * DrawCollisionRadiusScale);
	}
	MultiMapFixed::Draw();
}

uint32_t SpellDispenser::Process()
{
	Abode::Process();
	if (SpellSeed != NULL)
	{
		if (!SpellSeed->IsAvailable() || !IsTouching(SpellSeed, 0.001f))
		{
			SpellSeed = NULL;
			ProduceCount = 0;
			return 1;
		}
	}
	else if (IsActive() && DispensedMagicType != MAGIC_TYPE_NONE && IsBuilt() && IsRepaired())
	{
		ProduceCount++;
		if (ProduceCount >= ProduceEvery)
		{
			CreateOneOffSpellSeed();
		}
	}
	return 1;
}

GMagicInfo* SpellDispenser::GetMagicInfoProduced()
{
	return GMagicInfo::GetInfo()[DispensedMagicType];
}

MapCoords SpellDispenser::GetOneOffSpellSeedCreatePos()
{
	MapCoords pos = Pos;
	float     height = GetHeight() * 1.2f;
	pos.altitude += height;
	return pos;
}

OneOffSpellSeed* SpellDispenser::CreateOneOffSpellSeed()
{
	GSpellSeedInfo* seedInfo = GetMagicInfoProduced()->GetSpellSeedInfo();
	SPELL_SEED_TYPE seedType = GSpellSeedInfo::GetTypeFromInfo(seedInfo);
	POWER_UP_TYPE   powerUp;
	seedInfo->GetGestureForMagic(DispensedMagicType, &powerUp);
	MapCoords pos = GetOneOffSpellSeedCreatePos();
	SpellSeed = OneOffSpellSeed::Create(pos, seedType, powerUp, 1.0f);
	if (SpellSeed != NULL)
	{
		GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f, NULL);
		ProduceCount = 0;
		return SpellSeed;
	}
	return NULL;
}

uint32_t SpellDispenser::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char abodeText[200];
	char coordText[200];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		int       townId = (GetTown() != NULL && coords == NULL) ? GetTown()->ID : -1;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_SPELL_DISPENSER), townId,
		        relative.ConvertToText(coordText), GetAbodeText(abodeText), GetMagicInfoProduced()->GetMagicInfoText(),
		        GetYAngle(), GetScale(), (float)ProduceEvery);
		GSetup::WriteToFile(this, file, text, strlen(text));
		return true;
	}
	return false;
}

bool32_t SpellDispenser::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(SpellSeed);
		file.WriteIt(ProduceCount);
		file.WriteIt(ProduceEvery);
		file.WriteIt(Active);
		file.WriteIt(DispensedMagicType);
		return true;
	}
	return false;
}

bool32_t SpellDispenser::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&SpellSeed);
		file.ReadIt(ProduceCount);
		file.ReadIt(ProduceEvery);
		file.ReadIt(Active);
		file.ReadIt(DispensedMagicType);
		return true;
	}
	return false;
}

char* SpellDispenser::GetDebugText()
{
	return (char*)info->DebugString;
}

SCRIPT_OBJECT_TYPE SpellDispenser::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SPELL_DISPENSER;
}

void SpellDispenser::SetTown(Town* _town)
{
	if (GetTown() != NULL)
	{
		GetTown()->RemoveStructureFromTown(this);
	}
	if (_town != NULL)
	{
		_town->AddStructureToTown(this);
		index = GetTown()->AbodeList.count - 1;
	}
	town = _town;
}

Town* SpellDispenser::GetTownFromTown(Town* town)
{
	if (town == NULL)
	{
		town = GGame::g_game->GetPlayer(0)->towns.Get();
	}
	return town;
}

void SpellDispenser::SetActive(bool32_t active)
{
	Active = active;
	if (active)
	{
		CreateOneOffSpellSeed();
	}
}
