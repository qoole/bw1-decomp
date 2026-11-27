#include "GameTimeConstants.h"
#include "Villager.h"

#include "BigForest.h"
#include "BuildingSite.h"
#include "FelledTree.h"
#include "Forest.h"
#include "Player.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownInfo.h"
#include "Tree.h"
#include "Utils.h"
#include "VillagerInfo.h"

#define WOOD_CAPACITY_RATIO_EPSILON 0.00001f

// BW1W120 0075f4a0 BW1M119 0158d960
bool32_t Villager::CheckSatisfyWoodDesire()
{
	BigForest* bigForest;
	Forest*    forest;
	switch (DecideHowToGetWood(0, &bigForest, &forest))
	{
	case 1:
		return GotoStoragePitForDropOff();
	case 2:
		SetupMoveToOnFootpath(*bigForest, bigForest->GetArrivePos(this), VILLAGER_STATE_ARRIVES_AT_BIG_FOREST);
		return true;
	case 3:
		return VillagerGotoForest(forest, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
	}
	return false;
}

// BW1W120 0075f510 BW1M119 0158d660
uint32_t Villager::DecideHowToGetWood(int for_building, BigForest** big_forest, Forest** forest)
{
	MapCoords   dropoffPos;
	StoragePit* storagePit = GetStoragePit();
	float       searchDistance = GTownInfo::GetInfo()->ForestSearchDistance;
	uint32_t    woodStored;
	if (storagePit != NULL && storagePit->IsFunctional())
	{
		dropoffPos = storagePit->GetArrivePos();
		woodStored = storagePit->GetResource(RESOURCE_TYPE_WOOD);
	}
	else
	{
		Object* pot = (Object*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, dropoffPos, RESOURCE_TYPE_WOOD);
		woodStored = pot->GetResource(RESOURCE_TYPE_WOOD);
	}
	GetWoodCapacity();
	float dropoffDesire;
	float forestWeight;
	if (for_building)
	{
		forestWeight = 0.5f;
		if (woodStored > (uint32_t)GetWoodCapacity())
			dropoffDesire = 1.0f;
		else
			dropoffDesire = 0.0f;
	}
	else
	{
		dropoffDesire = 1.0f - ((float)GetWoodCapacity() + WOOD_CAPACITY_RATIO_EPSILON) /
		                           ((float)GetInfo()->MaxWoodCarried + WOOD_CAPACITY_RATIO_EPSILON);
		forestWeight = 1.0f - dropoffDesire;
	}
	dropoffDesire = GUtils::GetDistanceModifier(dropoffPos.GetDistance(Pos), searchDistance) * dropoffDesire;
	Forest* nearest;
	float   forestDesire;
	Town*   town = GetTown();
	if (town != NULL && (nearest = town->FindNearestForestToPos(Pos)) != NULL)
	{
		forestDesire = GUtils::GetDistanceModifier(nearest->Pos.GetDistance(Pos), searchDistance) * forestWeight;
	}
	else
	{
		nearest = Forest::FindClosestForest(Pos, searchDistance, false);
		if (nearest != NULL)
			forestDesire = GUtils::GetDistanceModifier(nearest->Pos.GetDistance(Pos), searchDistance) * forestWeight;
		else
			forestDesire = 0.0f;
	}
	if (dropoffDesire > forestDesire)
		return 1;
	if (forestDesire != 0.0f && nearest != NULL)
	{
		if (nearest->BigForestObject != NULL)
		{
			*big_forest = nearest->BigForestObject;
			return 2;
		}
		*forest = nearest;
		return 3;
	}
	return 0;
}

// BW1W120 0075f710 BW1M119 0158d600
bool32_t Villager::ForesterGotoForest()
{
	return CheckSatisfyWoodDesire();
}

// BW1W120 0075f720 BW1M119 0158d4e0
bool32_t Villager::VillagerGotoForest(Forest* forest, VILLAGER_STATES state)
{
	Tree*     centre = forest->GetForestCentreTree();
	MapCoords coords;
	if (centre != NULL)
		coords = centre->GetWorkingPos(this);
	else
		coords = forest->Pos;
	if (SetupMoveToWithHug(coords, state))
	{
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FORESTER_MOVE_TO_FOREST);
		return true;
	}
	return false;
}

// BW1W120 0075f7d0 BW1M119 0158d2d0
bool32_t Villager::ForesterMoveToForest()
{
	if (MoveToPos() != 7 || MoveState != 2)
		return true;
	uint16_t angles[3] = {0xfe00, 0, 0x200};
	float    bestDistance = 9999.0f;
	Tree*    bestTree = NULL;
	for (int i = 0; i < 3; i++)
	{
		MapCoords searchPos = Pos + GUtils::GetPosFromAngle((uint16_t)(GetGameAngle() + angles[i]), 10.0f);
		for (Tree* tree = dynamic_cast<Tree*>(searchPos.FindType(OBJECT_TYPE_FOREST_TREE, NULL)); tree != NULL;
		     tree = dynamic_cast<Tree*>(searchPos.FindType(OBJECT_TYPE_FOREST_TREE, tree)))
		{
			if (tree->GetForest())
			{
				float distance = GUtils::GetDistanceInMetres(tree->GetWorkingPos(this), searchPos);
				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestTree = tree;
				}
			}
		}
	}
	if (bestTree != NULL)
		SetupMoveToWithHug(bestTree->GetWorkingPos(this), VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
	return true;
}

// BW1W120 0075f930 BW1M119 0158d130
bool32_t Villager::ForesterArrivesAtForest()
{
	Tree* tree;
	switch (FindTreeNearVillager(&tree))
	{
	case 0: {
		Forest* forest = Forest::FindClosestForest(Pos, 50.0f, true);
		if (forest != NULL)
			forest->ToBeDeleted(false);
		break;
	}
	case 1: {
		MapCoords coords = tree->GetWorkingPos(this);
		return SetupMoveToWithHug(coords, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST) != 0;
	}
	case 10:
		TargetThing = NULL;
		SetGameAngle(GameAngle - 0x124);
		PlayAnimThenSetState(VILLAGER_STATE_FORESTER_CHOPS_TREE, 1);
		return true;
	}
	SetTopState(VILLAGER_STATE_FORESTER_FINISHED_FORESTERING);
	return ForesterFinishedForestering();
}

// BW1W120 0075f9e0 BW1M119 0158cf60
bool32_t Villager::ArrivesAtBigForest()
{
	int   woodCapacity = GetWoodCapacity();
	Town* town = GetTown();
	if (town != NULL && woodCapacity != 0)
	{
		Forest* forest = town->FindNearestForestToPos(Pos);
		if (forest != NULL)
		{
			BigForest* bigForest = forest->BigForestObject;
			if (bigForest != NULL)
			{
				MapCoords arrivePos = bigForest->GetArrivePos(this);
				if (AreWeThere(arrivePos, 0.0f))
				{
					uint32_t wood = bigForest->RemoveResource(RESOURCE_TYPE_WOOD, woodCapacity, NULL, NULL);
					if (wood != 0)
					{
						PickupWood(wood, bigForest->GetCarriedTreeType());
						GotWoodDecideWhatToDo();
					}
				}
				else
				{
					SetupMoveToWithHug(arrivePos, GetFinalState());
					return true;
				}
			}
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 0075fab0 BW1M119 0158cf10
bool32_t Villager::ArrivesAtBigForestForBuilding()
{
	return true;
}

// BW1W120 0075fac0 BW1M119 0158cdf0
bool32_t Villager::ForesterChopsTree()
{
	Tree* tree;
	if (TargetThing == NULL && FindTreeNearVillager(&tree))
	{
		TargetThing = FelledTree::Create(tree, this);
		tree->ToBeDeleted(false);
		return true;
	}
	if (TargetThing == NULL || !(((FelledTree*)TargetThing)->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) ||
	    TargetThing->IsAvailable() != true)
	{
		TargetThing = NULL;
		SetTopState(VILLAGER_STATE_FORESTER_FINISHED_FORESTERING);
	}
	return true;
}

// BW1W120 0075fb40 BW1M119 0158cd80
bool32_t Villager::ForesterChopsTreeForBuilding()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 0075fb60 BW1M119 0158ccf0
bool32_t Villager::ForesterFinishedForestering()
{
	if (ResourceHeld[RESOURCE_TYPE_WOOD] > 0)
		return GotWoodDecideWhatToDo();
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 0075fb90 BW1M119 0158cc90
bool32_t Villager::TakeWoodFromTreeForBuilding()
{
	return TakeWoodFromTree();
}

// BW1W120 0075fba0 BW1M119 0158cc40
bool32_t Villager::TakeWoodFromPotForBuilding()
{
	return TakeWoodFromPot();
}

// BW1W120 0075fbb0 BW1M119 0158cc00
bool32_t Villager::TakeWoodFromPot()
{
	return true;
}

// BW1W120 0075fbc0 BW1M119 0158cb10
bool32_t Villager::TakeWoodFromTree()
{
	Tree* tree;
	if (FindTreeNearVillager(&tree))
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_WOOD, 0.5f, Pos);
		SetTopState(VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
		return ForesterArrivesAtForest();
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 0075fc30 BW1M119 0158c980
bool32_t Villager::GotWoodDecideWhatToDo()
{
	if ((uint16_t)ResourceHeld[RESOURCE_TYPE_WOOD] > 0 &&
	    (!IsDisciple() || GVillagerInfo::GetDiscipleInfo()[DiscipleType].UsesNothingToDoState != true))
	{
		if (GetBuildingSite() != NULL)
		{
			Town* town = GetTown();
			if (town != NULL && town->IsBuildingSiteValid(GetBuildingSite()) &&
			    (GetBuildingSite()->IsBuilderNeeded() || DiscipleType == VILLAGER_DISCIPLE_BUILDER) &&
			    GotoBuildingSite(GetBuildingSite()) == true)
			{
				return true;
			}
		}
		if (!CheckNeededForBuilding())
		{
			SetTopState(VILLAGER_STATE_GOTO_STORAGE_PIT_FOR_DROP_OFF);
		}
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 0075fd00 BW1M119 0158c730
bool32_t Villager::FindTreeNearVillager(Tree** found_tree)
{
	float     bestDist = 99999.0f;
	Tree*     bestTree = NULL;
	MapCoords searchCoords = Pos;
	long      spiralA = 1;
	long      spiralB = 1;
	int       count = 9;
	do
	{
		Tree* tree = dynamic_cast<Tree*>(searchCoords.FindType(OBJECT_TYPE_FOREST_TREE, NULL));
		if (tree != NULL && !(tree->Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE))
		{
			MapCoords workingPos = tree->GetWorkingPos(this);
			float     dist = GUtils::GetDistanceInMetres(Pos, workingPos);
			if (dist < bestDist)
			{
				bestDist = dist;
				bestTree = tree;
			}
		}
		searchCoords += *GUtils::Spiral(spiralA, spiralB);
		--count;
	} while (count != 0);
	if (bestTree != NULL)
	{
		*found_tree = bestTree;
		MapCoords workingPos = bestTree->GetWorkingPos(this);
		if (IsTouching(workingPos))
			return 10;
		return 1;
	}
	return 0;
}

// BW1W120 0075fe20 BW1M119 0158c6c0
bool32_t Villager::ExitForesting(unsigned char state)
{
	TargetThing = NULL;
	return true;
}
