#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include "GameTimeConstants.h"
#include "Villager.h"

#include <windows.h> /* For max */

#include "chlasm/GStates.h"

#include "Abode.h"
#include "Field.h"
#include "FishFarm.h"
#include "Map.h"
#include "MapCoords.h"
#include "MultiMapFixed.h"
#include "Object.h"
#include "Player.h"
#include "ShowLine.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownCentre.h"
#include "Tree.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "WorshipSite.h"

// BW1W120 00756d30 BW1M119 0157b5f0
bool32_t Villager::InteractDecideWhatToDoForOtherVillager()
{
	MapCoords coords = Pos;
	int       count = 9;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		for (Object* object = coords.GetFirstObjectFixed(); object != NULL; object = object->GetMapChild(coords))
		{
			if (object != this && object->IsAvailable() && object->IsAbode())
			{
				if (CheckMoveHouse(dynamic_cast<Abode*>(object)) == true)
					return true;
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return DecideWhatToDo();
}

// BW1W120 00756e10 BW1M119 0157b580
bool32_t Villager::InteractDecideWhatToDo()
{
	return DecideWhatToDo();
}

// BW1W120 00756e20 BW1M119 0157b4d0
uint32_t Villager::GetDiscipleInteractState()
{
	switch (DiscipleType)
	{
	case VILLAGER_DISCIPLE_FARMER:
		return VILLAGER_STATE_CHECK_INTERACT_WITH_FIELD;
	case VILLAGER_DISCIPLE_FORESTER:
		return VILLAGER_STATE_CHECK_INTERACT_WITH_TREE;
	case VILLAGER_DISCIPLE_FISHERMAN:
		return VILLAGER_STATE_CHECK_INTERACT_WITH_FISH_FARM;
	case VILLAGER_DISCIPLE_BREEDER:
		return VILLAGER_STATE_CHECK_INTERACT_WITH_VILLAGER;
	case VILLAGER_DISCIPLE_BUILDER:
	case VILLAGER_DISCIPLE_MISSIONARY:
	case VILLAGER_DISCIPLE_CRAFTSMAN:
	case VILLAGER_DISCIPLE_CHANGE_HOUSE:
		return VILLAGER_STATE_CHECK_INTERACT_WITH_ABODE;
	}
	return 0;
}

#define VILLAGER_INTERACT_RANGE 6.0f

static Villager* SortVillager;

inline bool32_t SortedObject::operator<(SortedObject& other)
{
	float thisDistance = max(GetDistanceFromObject(SortVillager), 0.0f);
	float thisWeight = info->VillagerInteractDesire;
	float thisCalc = SortVillager->CalculateDesireChangeByDistance(thisDistance, VILLAGER_INTERACT_RANGE);
	float otherDistance = max(other.GetDistanceFromObject(SortVillager), 0.0f);
	float thisValue = thisCalc * thisWeight;
	float otherWeight = other.info->VillagerInteractDesire;
	float otherValue =
		SortVillager->CalculateDesireChangeByDistance(otherDistance, VILLAGER_INTERACT_RANGE) * otherWeight;
	return thisValue > otherValue;
}

// BW1W120 00756e80 BW1M119 0102d9a0
bool32_t Villager::FindCloseObjectsForInteract(LHOrderedLinkedList<SortedObject>* objects, const MapCoords& pos)
{
	MapCoords coords = pos;
	if (objects == NULL)
		return false;
	SortVillager = this;
	bool32_t found = false;
	int      count = 9;
	long     spiralX = 1;
	long     spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds())
		{
			for (MapCellIterator it = coords.GetFirstIterator(); it.object != NULL;
			     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
			{
				if (it.object != this && it.object->IsAvailable())
				{
					SortedObject* object = (SortedObject*)it.object;
					float         distance = max(object->GetDistanceFromObject(SortVillager), 0.0f);
					float         weight = object->info->VillagerInteractDesire;
					float         value =
						SortVillager->CalculateDesireChangeByDistance(distance, VILLAGER_INTERACT_RANGE) * weight;
					if (value > 0.001f)
					{
						ShowLine::Line(ShowLine::SHOW_LINE_VILLAGER_INTEREST, pos, object->Pos, value, 1.0f);
						objects->Insert(object);
						found = true;
					}
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

// BW1W120 00757180 BW1M119 0157b170
bool32_t Villager::CheckMoveHouse(Object* object)
{
	Abode* abode = dynamic_cast<Abode*>(object);
	if (abode != NULL)
	{
		float fullness;
		if (IsChild())
			fullness = abode->GetPercentAbodeFullWithChildren();
		else
			fullness = abode->GetPercentAbodeFullWithAdults();
		if (fullness < 1.0f)
		{
			ForceMoveVillagerToAbode(abode);
			return true;
		}
		Town* town = abode->GetTown();
		if (town != NULL)
			return CheckMoveIntoTown(*town);
	}
	return false;
}

// BW1W120 00757210 BW1M119 0157b080
bool32_t Villager::CheckMoveIntoTown(Town& target_town)
{
	Abode* abode = target_town.FindAbodeWithSpaceInTown(this, 0.0f);
	if (abode == NULL && target_town.IsSpaceForNewVillager())
	{
		abode = target_town.town_centre;
		if (abode == NULL)
			abode = target_town.AbodeList.head;
	}
	if (abode != NULL)
	{
		ForceMoveVillagerToAbode(abode);
		return true;
	}
	return false;
}

// BW1W120 00757260 BW1M119 0157b040
bool32_t Villager::CheckInteractWithAnimal()
{
	return false;
}

// BW1W120 00757270 BW1M119 0157ad60
bool32_t Villager::CheckInteractWithWorshipSite()
{
	MultiMapFixed* mmf = dynamic_cast<MultiMapFixed*>((Object*)TargetThing);
	if ((!mmf->IsBuilt() || mmf->GetDesireToBeRepaired() > 0.0f) && mmf->GetPlayer() == GetPlayer() &&
	    SetupBuildingObject(mmf) == true)
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_TO_BUILD, 0.5f, Pos);
		return true;
	}
	Town* town = GetTown();
	if (town != NULL)
	{
		WorshipSite* worshipSite = GetWorshipSite();
		if (worshipSite != NULL && worshipSite->GetPlayer() == ((Object*)TargetThing)->GetPlayer() &&
		    worshipSite->IsFunctional())
		{
			if (GetPlayer() != NULL)
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_SUPPLY_WORSHIP, 0.5f, Pos);
			if (CheckNeededForWorship() == true)
				return true;
			float percentage = 1.0 / (town->stats.NumAdults + town->stats.NumChildren) + town->worship_percentage;
			if (percentage <= 1.0f && town->GetTotemStatue() != NULL)
				town->GetTotemStatue()->SetWorshipPercentage(percentage);
			if (CheckNeededForWorship() == true)
				return true;
		}
	}
	return false;
}

// BW1W120 00757420 BW1M119 0157aa80
bool32_t Villager::CheckInteractWithAbode()
{
	MultiMapFixed* mmf = dynamic_cast<MultiMapFixed*>((Object*)TargetThing);
	if (mmf != NULL && mmf->IsAvailable())
	{
		bool canBuild = false;
		if (!mmf->IsBuilt() || mmf->GetDesireToBeRepaired() > 0.0f)
		{
			if (mmf->GetPlayer() == GetPlayer())
			{
				if (GetTown() == mmf->GetTown())
				{
					canBuild = true;
				}
				else if (mmf->IsTownCentre())
				{
					ForceMoveVillagerToAbode((Abode*)mmf);
					canBuild = true;
				}
			}
		}
		if (canBuild)
		{
			if (SetupBuildingObject(mmf) == 1)
			{
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_ABODES, 0.5f, Pos);
				return true;
			}
			return DecideWhatToDo();
		}
		if (CheckMoveHouse(mmf) == 1)
			return true;
		if (mmf->GetPlayer() != GetPlayer())
		{
			TradeTown = mmf->GetTown();
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			return true;
		}
		if (mmf->IsWorkshop())
		{
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			return true;
		}
		if (mmf == GetAbode())
			return GoHome();
	}
	return false;
}

// BW1W120 00757590 BW1M119 0157a940
bool32_t Villager::CheckInteractWithField()
{
	Field* field = dynamic_cast<Field*>((Object*)TargetThing);
	if (field->GetPlayer() == GetPlayer())
	{
		if (SetFarmerGotoField(field, 1) == 1)
		{
			if (GetPlayer() != NULL)
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_FOOD, 0.5f, Pos);
			return true;
		}
	}
	return false;
}

// BW1W120 00757610 BW1M119 0157a800
bool32_t Villager::CheckInteractWithFishFarm()
{
	FishFarm* fishFarm = dynamic_cast<FishFarm*>((Object*)TargetThing);
	if (fishFarm->GetPlayer() == GetPlayer())
	{
		if (VillagerBecomesFisherman(fishFarm) == 1)
		{
			if (GetPlayer() != NULL)
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_FOOD, 0.5f, Pos);
			return true;
		}
	}
	return false;
}

// BW1W120 00757690 BW1M119 0157a6d0
bool32_t Villager::CheckInteractWithTree()
{
	Tree* tree = dynamic_cast<Tree*>((Object*)TargetThing);
	if (tree != NULL && FindTreeNearVillager(&tree))
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_WOOD, 0.5f, Pos);
		SetTopState(VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
		return ForesterArrivesAtForest();
	}
	SetTopState(VILLAGER_STATE_INTERACT_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00757720 BW1M119 0157a690
bool32_t Villager::CheckInteractWithBall()
{
	return false;
}

// BW1W120 00757730 BW1M119 0157a650
bool32_t Villager::CheckInteractWithPot()
{
	return true;
}

// BW1W120 00757740 BW1M119 0157a610
bool32_t Villager::CheckInteractWithRock()
{
	return true;
}

// BW1W120 00757750 BW1M119 0157a5c0
bool32_t Villager::CheckInteractWithFootBall()
{
	return false;
}

// BW1W120 00757760 BW1M119 0157a420
bool32_t Villager::CheckInteractWithVillager()
{
	Villager* other = dynamic_cast<Villager*>((Object*)TargetThing);
	if (other != NULL && other->IsFunctional())
	{
		if (other->GetPlayer() == GetPlayer() && IsSexuallyActive() && other->IsSexuallyActive() &&
		    ((const GVillagerInfo*)info)->sex != ((const GVillagerInfo*)other->info)->sex)
		{
			MakeVillagesMeet(other, VILLAGER_STATE_START_HAVING_SEX, 0.562f);
			TargetThing = other;
			other->TargetThing = this;
			return true;
		}
		MakeVillagesMeet(other, VILLAGER_STATE_VILLAGER_GOSSIPS, 3.0f);
		return true;
	}
	return false;
}

// BW1W120 00757820 BW1M119 0157a390
void Villager::SetDiscipleFollower(VILLAGER_DISCIPLE disciple_type)
{
	Flags |= VILLAGER_FLAG_DISCIPLE_FOLLOWER;
	DiscipleType = disciple_type;
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}

// BW1W120 00757850 BW1M119 0157a340
bool32_t Villager::CheckInteractWithMagicLiving()
{
	return false;
}
