#include "PlannedMultiMapFixed.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "LandscapeConstants.h" /* For LandscapeExtent */
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "FootpathLink.h"
#include "Game.h"                 /* For class GGame */
#include "GameOSFile.h"           /* For class GameOSFile */
#include "MultiMapFixed.h"        /* For class MultiMapFixed */
#include "MultiMapFixedInfo.h"    /* For class GMultiMapFixedInfo */
#include "StandardBuildingSite.h" /* For class StandardBuildingSite */
#include "Town.h"                 /* For class Town */

PlannedMultiMapFixed::PlannedMultiMapFixed(const MapCoords& coords, const GMultiMapFixedInfo* info, float y_angle,
                                           float scale)
	: GameThingWithPos(coords)
{
	SetPos(coords);
	YAngle = y_angle;
	this->scale = scale;
	CreationTurn = GGame::g_game->data.GameTurn;
	this->info = info;
	WasConstructed = false;
	field_0x34 = 0;
}

PlannedMultiMapFixed::PlannedMultiMapFixed(MultiMapFixed* fixed) : GameThingWithPos(fixed->Pos)
{
	SetPos(fixed->Pos);
	YAngle = fixed->GetYAngle();
	scale = fixed->GetScale();
	info = fixed->GetInfo();
	CreationTurn = GGame::g_game->data.GameTurn;
	if (fixed->Constructed)
	{
		WasConstructed = true;
	}
	else
	{
		WasConstructed = false;
	}
}

int PlannedMultiMapFixed::GetAge()
{
	return GGame::g_game->data.GameTurn - CreationTurn;
}

float PlannedMultiMapFixed::GetInfluence()
{
	return GetScale() * info->influence;
}

float PlannedMultiMapFixed::GetDesireToBeRepaired()
{
	if (WasConstructed)
	{
		return info->DesireToBeRepaired;
	}
	return 0.0f;
}

void PlannedMultiMapFixed::Draw() {}

const char* PlannedMultiMapFixed::GetText()
{
	return info->DebugString;
}

BuildingSite* PlannedMultiMapFixed::CreateBuildingSite()
{
	return NEW(78) StandardBuildingSite(this);
}

bool32_t PlannedMultiMapFixed::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(YAngle);
		file.WriteIt(scale);
		file.WriteIt(WasConstructed);
		file.WriteIt(field_0x34);
		file.WriteIt(CreationTurn);
		file.WritePtr(FootpathLink.Get());
		file.WriteInfo(info.Get());
		return true;
	}
	return false;
}

bool32_t PlannedMultiMapFixed::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(YAngle);
		file.ReadIt(scale);
		file.ReadIt(WasConstructed);
		file.ReadIt(field_0x34);
		file.ReadIt(CreationTurn);
		file.ReadPtr((GameThing**)&FootpathLink);
		file.ReadInfo((const GBaseInfo**)&info);
		return true;
	}
	return false;
}

void PlannedMultiMapFixed::PostCreatePlanned(MultiMapFixed& fixed)
{
	if (fixed.FootpathLink)
	{
		delete fixed.FootpathLink;
	}
	fixed.FootpathLink = FootpathLink.Get();
	FootpathLink = NULL;
	Town* town = GetTown();
	if (town)
	{
		town->CheckWhenNewBuildingCreated(fixed);
	}
}
