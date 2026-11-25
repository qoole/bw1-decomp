#include <stdio.h> /* For sprintf */

#include <re_common.h> /* For ARRAY_SIZE */

#include "GameTimeConstants.h"
#include "TownSpellIcon.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "Game.h"             /* For class GGame */
#include "Game3DObject.h"     /* For SetPositionOnMap */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */
#include "SpellSeedInfo.h"    /* For class GSpellSeedInfo */
#include "Town.h"             /* For class Town */
#include "TownCentre.h"       /* For class TownCentre */
#include "WorshipSite.h"      /* For class WorshipSite */

// BW1W120 00748f60 BW1M119 null
void TownSpellIconNoOp();

TownSpellIcon::TownSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info,
                             Town* town, float y_angle, float scale, float param_7, int param_8)
	: SpellIcon(coords, icon_info, seed_info, y_angle, scale, param_7, param_8)
{
	this->town = town;
	if (town)
	{
		town->AddSpellIcon(this);
	}
}

TownSpellIcon::~TownSpellIcon() {}

void TownSpellIcon::ToBeDeleted(int delete_now)
{
	if (GetTown())
	{
		GetTown()->RemoveSpellIcon(this);
		town = NULL;
	}
	SpellIcon::ToBeDeleted(delete_now);
}

TownSpellIcon* TownSpellIcon::Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                     const GSpellSeedInfo* seed_info, Town* town, float y_angle, float scale,
                                     float param_7, int param_8)
{
	TownSpellIcon* icon = NEW(54) TownSpellIcon(coords, icon_info, seed_info, town, y_angle, scale, param_7, param_8);
	if (icon)
	{
		icon->CallVirtualFunctionsForCreation(coords);
	}
	return icon;
}

GPlayer* TownSpellIcon::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return NULL;
}

char* TownSpellIcon::GetInfoText(char* buffer)
{
	sprintf(buffer, "%s", seed_info->GetName());
	return buffer;
}

uint32_t TownSpellIcon::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 1;
}

TownCentreSpellIcon::TownCentreSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                         const GSpellSeedInfo* seed_info, TownCentre* town_centre, float y_angle,
                                         float scale, float param_7, int param_8)
	: TownSpellIcon(coords, icon_info, seed_info, town_centre->GetTown(), y_angle, scale, param_7, param_8)
{
	SetToZero();
}

TownCentreSpellIcon::~TownCentreSpellIcon() {}

void TownCentreSpellIcon::SetToZero()
{
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		PowerUpEnabled[i] = 0;
	}
}

void TownCentreSpellIcon::ToBeDeleted(int delete_now)
{
	if (Centre.Get())
	{
		Centre->RemoveSpellFromArray(this);
		Centre = NULL;
	}
	TownSpellIcon::ToBeDeleted(delete_now);
}

TownCentreSpellIcon* TownCentreSpellIcon::Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                                 const GSpellSeedInfo* seed_info, TownCentre* town_centre,
                                                 float y_angle, float scale, float param_7, int param_8)
{
	TownCentreSpellIcon* icon =
		NEW(139) TownCentreSpellIcon(coords, icon_info, seed_info, town_centre, y_angle, scale, param_7, param_8);
	if (icon)
	{
		icon->CallVirtualFunctionsForCreation(coords);
	}
	return icon;
}

void TownCentreSpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetShadowOnTexture(false);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), GetScale());
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetInfo()->GetMesh()), NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Create3DSpellObject();
	UpdateGraphicWithPULevels();
}

int TownCentreSpellIcon::GetSpellIconPlacementIndex()
{
	if (Centre.Get())
	{
		return Centre->GetSpellIconIndex(this);
	}
	return 0;
}

void TownCentreSpellIcon::SetPULevel(POWER_UP_TYPE power_up_type, bool enabled)
{
	PowerUpEnabled[power_up_type] = enabled;
	UpdateGraphicWithPULevels();
}

void TownCentreSpellIcon::UpdateGraphicWithPULevels()
{
	POWER_UP_TYPE level = POWER_UP_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (PowerUpEnabled[i])
		{
			level = (POWER_UP_TYPE)i;
		}
	}
	if (graphic.Get())
	{
		graphic.Get()->SetPowerUpType(level);
	}
}

WorshipSite* TownSpellIcon::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

WorshipSpellIcon* TownSpellIcon::GetWorshipSpellIcon()
{
	WorshipSpellIcon* icon = NULL;
	WorshipSite*      site = GetWorshipSite();
	if (site)
	{
		icon = site->GetSpellIconFromSpellSeedInfo(seed_info.Get());
	}
	return icon;
}

void TownSpellIconNoOp() {}

bool32_t TownSpellIcon::Save(GameOSFile& file)
{
	if (SpellIcon::Save(file))
	{
		file.WritePtr(town.Get());
		return true;
	}
	return false;
}

bool32_t TownSpellIcon::Load(GameOSFile& file)
{
	if (SpellIcon::Load(file))
	{
		file.ReadPtr((GameThing**)&town);
		return true;
	}
	return false;
}

bool32_t TownCentreSpellIcon::Save(GameOSFile& file)
{
	if (TownSpellIcon::Save(file))
	{
		file.WritePtr(Centre.Get());
		file.WriteArray(PowerUpEnabled, POWER_UP_TYPE_LAST);
		return true;
	}
	return false;
}

bool32_t TownCentreSpellIcon::Load(GameOSFile& file)
{
	if (TownSpellIcon::Load(file))
	{
		file.ReadPtr((GameThing**)&Centre);
		file.ReadArray(PowerUpEnabled);
		return true;
	}
	return false;
}
