#include "RandomBuildingPlacement.h"
#include <math.h>  /* For asin, sqrt */
#include <stdio.h> /* For sprintf */

#include <Lionhead/LH3DLib/development/LH3DPolygonIsland.h> /* For class LH3DPolygonIsland */
#include <Lionhead/LHFile/ver3.0/LHDir.h>                   /* For struct LHDir */
#include <LHALL/Released/Headers/LHReleasedOSFile.h>        /* For class LHReleasedOSFile */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For class LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F, TWO_PI */

#include "Citadel.h"           /* For class Citadel */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "MapCoords.h"         /* For struct MapCoords */
#include "MapCoordsMeters.h"   /* For MapCoords::MetersX */
#include "Player.h"            /* For class GPlayer */
#include "Rand.h"              /* For GAME_RAND */
#include "Setup.h"             /* For class GSetup */
#include "SetupGameData.h"     /* For class setupgamedata */
#include "Town.h"              /* For class Town */
#include "TownCentre.h"        /* For class TownCentre */
#include "TribeInfo.h"         /* For class GTribeInfo */
#include "WorshipSite.h"       /* For class WorshipSite */

GPlayer*                          RandomBuildingPlacement::PlacementPlayer;
static LH3DPolygonIsland::SPoint* CurrentCitadelPoint;
float                             RandomBuildingPlacement::BrushWidth;
float                             RandomBuildingPlacement::BrushDepth;
float                             RandomBuildingPlacement::BrushRadius;
setupgamedata                     setupgamedata::Current;
static float                      FurthestDistance;
static int                        PlayerCount;
static char                       TribeBrushFile[256];
static char                       FeaturesBrushFile[256];

static SPELL_SEED_TYPE DefaultSpells[4] = {SPELL_SEED_TYPE_WATER, SPELL_SEED_TYPE_WOOD, SPELL_SEED_TYPE_HEAL,
                                           SPELL_SEED_TYPE_FOOD};

static SPELL_SEED_TYPE TribeSpells[TRIBE_TYPE_LAST][3] = {
	{SPELL_SEED_TYPE_PHYSICAL_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT},
	{SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_STORM, SPELL_SEED_TYPE_LIGHTNING_BOLT},
	{SPELL_SEED_TYPE_STORM, SPELL_SEED_TYPE_WATER, SPELL_SEED_TYPE_FIRE},
	{SPELL_SEED_TYPE_HEAL, SPELL_SEED_TYPE_NATURE, SPELL_SEED_TYPE_STORM},
	{SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT},
	{SPELL_SEED_TYPE_PHYSICAL_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_WATER},
	{SPELL_SEED_TYPE_NATURE, SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_WOOD},
	{SPELL_SEED_TYPE_FOOD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT},
	{SPELL_SEED_TYPE_WATER, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_NATURE},
};

float RandomBuildingPlacement::GetAngleSubtended(float near_distance, float width)
{
	float distance = sqrt((near_distance + width) * (near_distance + width) + width * width);
	return 2.0f * asin(width / distance);
}

void RandomBuildingPlacement::AltitudeRange::Measure(const MapCoords& centre, float radius)
{
	float count = 0.0f;
	float total = 0.0f;

	Highest = 0.0f;
	Lowest = 255.0f;
	do
	{
		for (float angle = 0.0f; angle < TWO_PI; angle += PI_F / 10.0f)
		{
			MapCoords pos = centre;
			pos.SetMetersX(pos.MetersX() + sin(angle) * radius);
			pos.SetMetersZ(pos.MetersZ() + cos(angle) * radius);
			float altitude = LH3DIsland::GetAltitude(pos);
			total += altitude;
			count += 1.0f;
			if (altitude > Highest)
			{
				Highest = altitude;
			}
			if (altitude < Lowest)
			{
				Lowest = altitude;
			}
		}
		radius -= 2.0f;
	} while (radius > 0.0f);
	Range = Highest - Lowest;
	Average = total / count;
}

void RandomBuildingPlacement::GetCurrentCitadelPos(MapCoords* pos)
{
	pos->CellX = CurrentCitadelPoint->Y;
	pos->CellZ = CurrentCitadelPoint->X;
}

float RandomBuildingPlacement::GetPlayerDistanceScale(Town* town)
{
	float nearest = 100000.0f;
	for (int i = 0; i < PlayerCount; i++)
	{
		Citadel* citadel = GGame::g_game->GetPlayer(i)->GetCitadel();
		if (town->Pos.GetDistance(citadel->Pos) < nearest)
		{
			nearest = town->Pos.GetDistance(citadel->Pos);
		}
	}
	return 1.0f / FurthestDistance * nearest;
}

void RandomBuildingPlacement::AddSpells(Town* town, int count)
{
	TownCentre* centre = town->town_centre;
	int         added = 0;
	for (int i = 0; added != count && i != 31; i++)
	{
		if (i < SPELL_SEED_TYPE_FLOCK_FLYING && setupgamedata::Current.Spells[i] &&
		    centre->AddSpell((SPELL_SEED_TYPE)i))
		{
			added++;
		}
	}
}

void RandomBuildingPlacement::AddTribeSpells(Town* town, WorshipSite* worship_site)
{
	TownCentre* centre = town->town_centre;
	int         first = GAME_RAND(509, 3);
	int         added = 0;
	if (!setupgamedata::Current.any_spell_in_list(TribeSpells[town->GetTribe() - GTribeInfo::Infos], 3))
	{
		AddSpells(town, 2);
	}
	else if (centre != NULL)
	{
		if (centre->AddSpell(TribeSpells[town->GetTribe() - GTribeInfo::Infos][first]))
		{
			added = 1;
		}
		int second = (first + 1) % 3;
		if (centre->AddSpell(TribeSpells[town->GetTribe() - GTribeInfo::Infos][second]))
		{
			added++;
		}
		if (added != 2)
		{
			centre->AddSpell(TribeSpells[town->GetTribe() - GTribeInfo::Infos][(second + 1) % 3]);
			added++;
			if (added != 2)
			{
				AddSpells(town, 2 - added);
			}
		}
	}
	if (worship_site != NULL)
	{
		worship_site->AddTownSpells(town);
	}
}

char* RandomBuildingPlacement::LoadTribeBrush(int tribe_index)
{
	LHReleasedOSFile file;
	LHDir            dir;
	int              count = 0;

	sprintf(TribeBrushFile, "scripts\\brushes\\%s\\%s*.txt",
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type],
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type]);
	if (file.DirFindFirst(TribeBrushFile, &dir, FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NORMAL) == LH_FILE_RESULT_OK)
	{
		count = 1;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			count++;
		}
		file.DirFindEnd(&dir);
	}
	sprintf(TribeBrushFile, "scripts\\brushes\\%s\\%s_%u.txt",
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type],
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type], GAME_RAND(745, count) + 1);
	GSetup::LoadBrushSize(TribeBrushFile);
	return TribeBrushFile;
}

char* RandomBuildingPlacement::LoadFeaturesBrush(char* tribe_name)
{
	LHReleasedOSFile file;
	LHDir            dir;
	int              count = 0;

	sprintf(FeaturesBrushFile, "scripts\\brushes\\features\\%s\\%s*.txt", tribe_name, tribe_name);
	if (file.DirFindFirst(FeaturesBrushFile, &dir, FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NORMAL) == LH_FILE_RESULT_OK)
	{
		count = 1;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			count++;
		}
		file.DirFindEnd(&dir);
	}
	int number = GAME_RAND(768, count) + 1;
	sprintf(FeaturesBrushFile, "scripts\\brushes\\%s\\%s_%u.txt", tribe_name, tribe_name, number);
	sprintf(FeaturesBrushFile, "scripts\\brushes\\features\\%s\\%s_%u.txt", tribe_name, tribe_name, number);
	GSetup::LoadBrushSize(FeaturesBrushFile);
	return FeaturesBrushFile;
}
