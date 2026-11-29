#include <windows.h> /* For min */

#include "PlayerComputer.h"

#include "Abode.h"
#include "BuildingSite.h"
#include "Citadel.h"
#include "FireEffect.h"
#include "Game.h"
#include "MagicEffectInfo.h"
#include "MapCoords.h"
#include "Player.h"
#include "Scaffold.h"
#include "Town.h"
#include "WorshipSite.h"

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsFood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		if (desire > bestDesire)
		{
			bestDesire = desire;
			bestTown = town;
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		node.Argument.IntValue = (long)(bestTown->CalculateFoodNeededForWholeTown() -
		                                (unsigned long)bestTown->CalculateActualAmountOfFood());
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsWood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		if (town->GetStoragePit() != NULL)
		{
			float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresFood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_FOOD);
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresWood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_WOOD);
}

float GComputerPlayer::FindBurningAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() != NULL && abode->GetFireEffect()->IsAboveReactionTemperature())
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindDamagedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() == NULL)
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindUnprotectedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL)
	{
		MAGIC_TYPE type = MAGIC_TYPE_PHYSICAL_SHIELD;
		if (abode->GetFireEffect() != NULL)
		{
			type = MAGIC_TYPE_SHIELD;
		}
		if (!IsSpellAtPos(abode->Pos, type, 0.0f))
		{
			node.RelevantObject = abode;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowPosibleIsShieldSpell(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (GetPlayer()->GetCitadel() != NULL)
	{
		MAGIC_TYPE type = MAGIC_TYPE_SHIELD;
		if (abode == NULL || abode->GetFireEffect() == NULL || IsSpellAtPos(abode->Pos, type, 0.0f))
		{
			type = MAGIC_TYPE_PHYSICAL_SHIELD;
			if (abode != NULL && IsSpellAtPos(abode->Pos, type, 0.0f))
			{
				return 0.0f;
			}
		}
		return FindSpellIconAndReturnDesireToCast(node, type, abode->Pos);
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWaterSpell(CPDesireNode& node)
{
	return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WATER, *(MapCoords*)NULL) * 2.0f, 1.0f);
}

float GComputerPlayer::BestAggressiveSpellToCast(MAGIC_TYPE type, const MapCoords& pos)
{
	return GMagicEffectInfo::GetInfo()[type].Aggressiveness;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForFoodSpell(CPDesireNode& node)
{
	MapCoords* pos = NULL;
	Town*      town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* dropObject = town->GetResourceDropObject(RESOURCE_TYPE_FOOD);
		if (dropObject != NULL)
		{
			pos = &dropObject->Pos;
		}
	}
	else
	{
		GameThingWithPos* thing = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (thing != NULL)
		{
			pos = &thing->Pos;
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_FOOD, *pos);
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWoodSpell(CPDesireNode& node)
{
	MapCoords* pos = NULL;
	Town*      town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* dropObject = town->GetResourceDropObject(RESOURCE_TYPE_WOOD);
		if (dropObject != NULL)
		{
			pos = &dropObject->Pos;
		}
	}
	else
	{
		GameThingWithPos* thing = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (thing != NULL)
		{
			pos = &thing->Pos;
		}
		else
		{
			BuildingSite* site = dynamic_cast<BuildingSite*>(node.GetParentObject());
			if (site != NULL && site->GetBuilding() != NULL)
			{
				pos = &site->GetBuilding()->Pos;
			}
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WOOD, *pos);
}

float GComputerPlayer::FindWorshipSiteAndReturnHowHungryIsWorshipSite(CPDesireNode& node)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		float        bestDesire = 0.0f;
		WorshipSite* bestSite = NULL;
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				float desire = site->CalculateDesireForFood();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			node.Argument.IntValue = bestSite->CalculateFoodNeededFromTown();
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsVillagers(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDesire = 0.0f;
	Citadel*     citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				float desire = site->GetDesireForVillagerAvailableFromTown();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillFoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		desire *= town->GetBeliefAttackImportanceMultiplier(GetPlayer());
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillWoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_WOOD);
		desire *= town->GetBeliefAttackImportanceMultiplier(GetPlayer());
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	GPlayer* player = dynamic_cast<GPlayer*>(node.GetParentObject());
	Town*    town = NULL;
	if (player != NULL)
	{
		float desire = FindBestTownToTakeOver(player, &town);
		if (town != NULL)
		{
			node.RelevantObject = town;
		}
		return desire;
	}
	return 0.0f;
}

float GComputerPlayer::FindAnyPlayersTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	Town* town;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			float desire = FindBestTownToTakeOver(player, &town);
			if (town != NULL && desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
	}
	return bestDesire;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToDestroy(CPDesireNode& node)
{
	return FindTownAndReturnHowMuchIWantToTakeOver(node);
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToCombine(CPDesireNode& node)
{
	float abodesDesire = 0.0f;
	float civicDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		abodesDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES);
		civicDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
	}
	if (civicDesire > abodesDesire)
	{
		Scaffold* scaffold = NULL;
		FindScaffoldAndDesireToUse(&scaffold);
		if (scaffold != NULL)
		{
			node.RelevantObject = scaffold;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindScaffoldAndReturnHowSuitibleToCombine(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetParentObject());
	if (scaffold != NULL)
	{
		Scaffold* other = scaffold;
		FindScaffoldAndDesireToUse(&other);
		if (other != scaffold)
		{
			node.RelevantObject = other;
			return 1.0f;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CombineTwoScaffolds(CPDesireNode& node)
{
	Scaffold* first = dynamic_cast<Scaffold*>(node.GetRelevantObject());
	Scaffold* second = dynamic_cast<Scaffold*>(node.GetChildObject());
	if (ValidateObject(first != NULL, "No First Scaffold") && ValidateObject(second != NULL, "No Second Scaffold") &&
	    ActionPickupObject(first))
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(1268) PlayerSubActionArgument(second)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToUse(CPDesireNode& node)
{
	Scaffold* scaffold = NULL;
	FindScaffoldAndDesireToUse(&scaffold);
	if (scaffold != NULL)
	{
		node.RelevantObject = scaffold;
		return 1.0f;
	}
	return 0.0f;
}
