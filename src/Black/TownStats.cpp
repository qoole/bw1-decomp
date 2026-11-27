#include "TownStats.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include "Abode.h"                /* For class Abode */
#include "AbodeInfo.h"            /* For class GAbodeInfo */
#include "BuildingSite.h"         /* For class BuildingSite */
#include "Game.h"                 /* For class GGame */
#include "Global.h"               /* For struct GGlobal */
#include "PlannedMultiMapFixed.h" /* For class PlannedMultiMapFixed */
#include "Player.h"               /* For class GPlayer */
#include "Wonder.h"               /* For class Wonder */
#include "Villager.h"             /* For class Villager */
#include "VillagerInfo.h"         /* For class GVillagerInfo */

void TownStats::SetToZero()
{
	int i;
	NumAdults = 0;
	NumChildren = 0;
	NumAbodes = 0;
	NumWonders = 0;
	NumPlannedWonders = 0;
	NumPlannedBuildings = 0;
	NumBuildingSites = 0;
	NumCivicBuildings = 0;
	NumCivicBuildingSites = 0;
	NumPlannedCivicBuildings = 0;
	NumWonderSites = 0;
	TotalSpaceLeftInAbodes = 0;
	MaxVillagersInAbodes = 0;
	RecentDeaths = 0;
	NumChildrenAdded = 0;
	MaxChildrenInAbodes = 0;
	NumAbodesAdded = 0;
	VillagerSpaceLeftInAbodes = 0;
	ChildSpaceLeftInAbodes = 0;
	LastDeathTurn = 0;
	NumDeaths = 0;
	LastAbodeAddedTurn = 0;
	FoodReqiredForDinner = 0;
	FoodUsed = 0;
	WoodUsed = 0;
	AverageFoodUsed = 0;
	AverageWoodUsed = 0;
	TotalFood = 0;
	TotalWood = 0;
	TotalBuildingSiteCost = 0;
	NumWounded = 0;
	for (i = 0; i < SEX_TYPE_LAST; i++)
	{
		NumOfSex[i] = 0;
	}
	for (i = 0; i < VILLAGER_DISCIPLE_LAST; i++)
	{
		NumDisciples[i] = 0;
	}
	for (i = 0; i < ABODE_NUMBER_LAST; i++)
	{
		NumAbodesOfNumber[i] = 0;
	}
	for (i = 0; i < TOWN_STATS_PLAYER_COUNT; i++)
	{
		DeathsByOwner[i] = 0;
	}
	for (i = 0; i < DEATH_REASON_LAST; i++)
	{
		Deaths[i] = 0;
	}
	for (i = 0; i < TOWN_STATS_PLAYER_COUNT + 1; i++)
	{
		DeathsByKiller[i] = 0;
	}
}

void TownStats::Add(Villager* villager)
{
	if (villager->IsChild())
	{
		NumChildrenAdded++;
		NumChildren++;
	}
	else
	{
		NumAdults++;
	}
	NumOfSex[((const GVillagerInfo*)villager->info)->sex]++;
	FoodReqiredForDinner += ((const GVillagerInfo*)villager->info)->FoodReqiredForDinner;
	TotalFood += villager->ResourceHeld[RESOURCE_TYPE_FOOD];
	TotalWood += villager->ResourceHeld[RESOURCE_TYPE_WOOD];
	if (villager->IsDisciple())
	{
		NumDisciples[villager->DiscipleType]++;
	}
}

void TownStats::Remove(Villager* villager)
{
	if (villager->IsChild())
	{
		NumChildren--;
	}
	else
	{
		NumAdults--;
	}
	NumOfSex[((const GVillagerInfo*)villager->info)->sex]--;
	FoodReqiredForDinner -= ((const GVillagerInfo*)villager->info)->FoodReqiredForDinner;
	TotalFood -= villager->ResourceHeld[RESOURCE_TYPE_FOOD];
	TotalWood -= villager->ResourceHeld[RESOURCE_TYPE_WOOD];
	if (villager->IsDisciple())
	{
		NumDisciples[villager->DiscipleType]--;
	}
}

void TownStats::ChildToAdult(Villager* villager)
{
	if (villager->GetAbode())
	{
		VillagerSpaceLeftInAbodes--;
		ChildSpaceLeftInAbodes++;
	}
	NumChildren--;
	NumAdults++;
}

void TownStats::VillagerMoveOutOfAbode(Villager* villager)
{
	if (villager->IsChild())
	{
		ChildSpaceLeftInAbodes++;
		TotalSpaceLeftInAbodes++;
	}
	else
	{
		VillagerSpaceLeftInAbodes++;
		TotalSpaceLeftInAbodes++;
	}
}

void TownStats::VillagerMoveIntoAbode(Villager* villager)
{
	if (villager->IsChild())
	{
		ChildSpaceLeftInAbodes--;
		TotalSpaceLeftInAbodes--;
	}
	else
	{
		VillagerSpaceLeftInAbodes--;
		TotalSpaceLeftInAbodes--;
	}
}

void TownStats::DebugText(bool32_t drawing)
{
	if (GGlobal::Global.debug.ShowVillagerDebugText && drawing == false)
	{
		char text[224];
		int  i;
		sprintf(text, " pop:%d room:%f Jobs[", NumAdults + NumChildren, TotalSpaceLeftInAbodes);
		sprintf(text + strlen(text) - 1, "] Sex[");
		for (i = 0; i < SEX_TYPE_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", NumOfSex[i]);
		}
		sprintf(text + strlen(text) - 1, "]");
		GGlobal::Global.debug.SetMessage(text);
		sprintf(text, "Last Death[%d], Unburied[%d] by job: ", LastDeathTurn, NumDeaths);
		for (i = 0; i < TOWN_STATS_PLAYER_COUNT; i++)
		{
			sprintf(text + strlen(text), "%d ", DeathsByOwner[i]);
		}
		sprintf(text + strlen(text) - 1, "by reason: ");
		for (i = 0; i < DEATH_REASON_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", Deaths[i]);
		}
		sprintf(text + strlen(text) - 1, "who killed: ");
		for (i = 0; i < TOWN_STATS_PLAYER_COUNT + 1; i++)
		{
			sprintf(text + strlen(text), "%d ", DeathsByKiller[i]);
		}
		sprintf(text + strlen(text) - 1, "Disciples: ");
		for (i = 0; i < VILLAGER_DISCIPLE_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", NumDisciples[i]);
		}
		GGlobal::Global.debug.SetMessage(text);
	}
}

void TownStats::VillagerDead(Villager* villager, DEATH_REASON reason, GPlayer* player, float)
{
	LastDeathTurn = GGame::g_game->data.GameTurn;
	NumDeaths++;
	if (player == NULL)
	{
		player = &GGame::g_game->players[GGame::g_game->NeutralPlayerIndex];
	}
	DeathsByKiller[player->GetPlayerNumber()]++;
	Deaths[reason]++;
	DeathsByOwner[0]++;
	RecentDeaths++;
}

uint32_t TownStats::GetRecentDeaths()
{
	return RecentDeaths;
}

void TownStats::ProcessBirthday()
{
	if (AverageFoodUsed != 0.0f)
	{
		AverageFoodUsed = (FoodUsed / (NumAdults + NumChildren) + AverageFoodUsed) * 0.5f;
	}
	else if (NumAdults + NumChildren != 0)
	{
		AverageFoodUsed = FoodUsed / (NumAdults + NumChildren);
	}
	if (AverageWoodUsed != 0.0f)
	{
		FoodUsed = 0.0f;
		AverageWoodUsed = (AverageWoodUsed + WoodUsed) * 0.5f;
		WoodUsed = 0.0f;
	}
	else
	{
		AverageWoodUsed = WoodUsed;
		FoodUsed = 0.0f;
		WoodUsed = 0.0f;
	}
}

void TownStats::Add(Abode* abode)
{
	VillagerSpaceLeftInAbodes += abode->GetInfo()->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes += abode->GetInfo()->MaxChildrenInAbode;
	TotalSpaceLeftInAbodes += abode->GetInfo()->MaxVillagersInAbode + abode->GetInfo()->MaxChildrenInAbode;
	NumAbodesAdded++;
	if (dynamic_cast<Wonder*>(abode))
	{
		NumWonders++;
	}
	if (abode->GetInfo()->MaxVillagersInAbode + abode->GetInfo()->MaxChildrenInAbode != 0)
	{
		NumAbodes++;
		MaxVillagersInAbodes += abode->GetInfo()->MaxVillagersInAbode;
		MaxChildrenInAbodes += abode->GetInfo()->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings++;
	}
	NumAbodesOfNumber[abode->GetInfo()->AbodeNumber]++;
}

void TownStats::Remove(Abode* abode)
{
	TotalSpaceLeftInAbodes -= abode->GetInfo()->MaxVillagersInAbode + abode->GetInfo()->MaxChildrenInAbode;
	VillagerSpaceLeftInAbodes -= abode->GetInfo()->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes -= abode->GetInfo()->MaxChildrenInAbode;
	if (dynamic_cast<Wonder*>(abode))
	{
		NumWonders--;
	}
	if (abode->GetInfo()->MaxVillagersInAbode + abode->GetInfo()->MaxChildrenInAbode != 0)
	{
		NumAbodes--;
		MaxVillagersInAbodes -= abode->GetInfo()->MaxVillagersInAbode;
		MaxChildrenInAbodes -= abode->GetInfo()->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings--;
	}
	NumAbodesOfNumber[abode->GetInfo()->AbodeNumber]--;
}

void TownStats::Add(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings++;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings++;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders++;
	}
}

void TownStats::Add(BuildingSite* site)
{
	NumBuildingSites++;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites++;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites++;
	}
	TotalBuildingSiteCost += site->GetWoodForStats();
}

void TownStats::Remove(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings--;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings--;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders--;
	}
}

void TownStats::Remove(BuildingSite* site)
{
	NumBuildingSites--;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites--;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites--;
	}
	TotalBuildingSiteCost -= site->GetWoodForStats();
}

float TownStats::GetNumChildren()
{
	return NumChildren;
}

float TownStats::GetAverageAbodeSize()
{
	if (NumAbodes != 0)
	{
		return (float)(NumAdults + NumChildren) / NumAbodes;
	}
	return 0.0f;
}

float TownStats::GetAveragePopulationPerAbode()
{
	if (NumAbodes != 0)
	{
		return (float)(NumAdults + NumChildren) / NumAbodes;
	}
	return 0.0f;
}

void TownStats::IncrementNumOfDisciples(VILLAGER_DISCIPLE disciple)
{
	if (disciple)
	{
		NumDisciples[disciple]++;
	}
}

void TownStats::DecrementNumOfDisciples(VILLAGER_DISCIPLE disciple)
{
	if (disciple)
	{
		NumDisciples[disciple]--;
	}
}
