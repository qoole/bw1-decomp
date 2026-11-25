#include "GameTimeConstants.h"
#include "Villager.h"

#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For class LHOrderedLinkedList */

#include "Field.h"
#include "Game.h"
#include "MobileObjectInfo.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"

#define NUM_FOOD_LOCATIONS          3
#define FOOD_DROP_OFF_MAX_DISTANCE  500.0f
#define FOOD_CAPACITY_RATIO_EPSILON 0.00001f

enum FOOD_LOCATION_TYPE
{
	FOOD_LOCATION_TYPE_FISH_FARM = 0,
	FOOD_LOCATION_TYPE_FIELD = 1,
	FOOD_LOCATION_TYPE_FLOCK = 2,
};

struct Glocation
{
	float    Desire;
	void*    Place;
	uint32_t Type;

	// BW1W120 inlined BW1M119 0157fd90
	bool operator<(Glocation& other) { return Desire > other.Desire; }
};

bool32_t Villager::FarmerLookForField()
{
	return false;
}

bool32_t Villager::VillagerBecomesFarmer(Field* field)
{
	Field* bestField = field;
	if (bestField == NULL)
	{
		Town* town = GetTown();
		if (town != NULL)
			bestField = town->FindBestField(this, (float*)&field);
	}
	if (bestField != NULL)
		return SetFarmerGotoField(bestField, 0);
	return false;
}

bool32_t Villager::SetFarmerGotoField(Field* field, int activity)
{
	MapCoords* fieldPos = &field->GetArrivePos();
	MapCoords  arrivePos;
	arrivePos.SetWholeX(fieldPos->WholeX());
	arrivePos.SetWholeZ(fieldPos->WholeZ());
	arrivePos.SetAltitude(fieldPos->Altitude());
	Field* toField;
	switch (field->GetFieldActivity(activity))
	{
	case 1:
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		TargetThing = field;
		SetupMoveToOnFootpath(*field, arrivePos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		toField = (Field*)TargetThing;
		FarmPos = toField->GetRandomFieldPos();
		break;
	case 2:
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		TargetThing = field;
		SetupMoveToOnFootpath(*field, arrivePos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		toField = (Field*)TargetThing;
		FarmPos = toField->GetRandomFieldPos();
		break;
	default:
		return false;
	}
	return true;
}

bool32_t Villager::FarmerArrivesAtFarm()
{
	MapCoords harvestPos;
	switch (((Field*)TargetThing)->GetFieldActivity(0))
	{
	case 1:
		CarriedObjectType = CARRIED_OBJECT_NONE;
		if (AreWeThere(FarmPos, 0.0f))
		{
			Field* toField = (Field*)TargetThing;
			FarmPos = toField->GetRandomFieldPos();
			PlayAnimThenSetState(VILLAGER_STATE_FARMER_PLANTS_CROP, 1);
			return true;
		}
		SetupMoveToPos(FarmPos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		return true;
	case 2:
		if (((Field*)TargetThing)->GetHarvestCropPos(this, harvestPos))
		{
			if (AreWeThere(FarmPos, 0.0f))
			{
				FarmPos = ((Field*)TargetThing)->GetRandomFieldPos();
				PlayAnimThenSetState(VILLAGER_STATE_FARMER_DIGS_UP_CROP, 1);
				return true;
			}
			SetupMoveToPos(FarmPos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
			return true;
		}
		break;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::FarmerDigsUpCrop()
{
	Field*   field = (Field*)TargetThing;
	uint32_t food = field->RemoveFood((float)GetFoodCapacity());
	if (food > 0)
	{
		PickupFood(food);
		float cropFoodValue = GMobileObjectInfo::InfoList[MOBILE_OBJECT_INFO_CROP].FoodValue;
		if (cropFoodValue > (float)GetFoodCapacity())
			return GotoStoragePitForDropOff();
	}
	SetTopState(VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
	return true;
}

bool32_t Villager::FarmerPlantsCrop()
{
	if (((Field*)TargetThing)->PlantCrop(Pos))
	{
		if (((Field*)TargetThing)->GetPlantCropPos())
		{
			SetTopState(VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
			return true;
		}
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::CheckSatisfyFoodDesire()
{
	Town*                          town = GetTown();
	LHOrderedLinkedList<Glocation> list;
	Glocation                      locations[NUM_FOOD_LOCATIONS];
	for (uint32_t i = 0; i < NUM_FOOD_LOCATIONS; i++)
	{
		locations[i].Type = i;
		switch (i)
		{
		case FOOD_LOCATION_TYPE_FISH_FARM:
			locations[FOOD_LOCATION_TYPE_FISH_FARM].Place =
				town->FindBestFishFarm(this, &locations[FOOD_LOCATION_TYPE_FISH_FARM].Desire);
			break;
		case FOOD_LOCATION_TYPE_FIELD:
			locations[FOOD_LOCATION_TYPE_FIELD].Place =
				town->FindBestField(this, &locations[FOOD_LOCATION_TYPE_FIELD].Desire);
			break;
		case FOOD_LOCATION_TYPE_FLOCK:
			locations[FOOD_LOCATION_TYPE_FLOCK].Place =
				town->FindBestFlock(this, &locations[FOOD_LOCATION_TYPE_FLOCK].Desire);
			break;
		}
		list.Insert(&locations[i]);
	}
	float     fullness = 1.0f - ((float)GetFoodCapacity() + FOOD_CAPACITY_RATIO_EPSILON) /
	                                ((float)GetInfo()->MaxFoodCarried + FOOD_CAPACITY_RATIO_EPSILON);
	MapCoords dropOffPos = GetResourceDropoffPos(RESOURCE_TYPE_FOOD);
	float     dropOffDesire =
		GUtils::GetDistanceModifier(dropOffPos.GetDistance(Pos), FOOD_DROP_OFF_MAX_DISTANCE) * fullness;
	Glocation* best = list.GetHead()->GetData();
	if (dropOffDesire > best->Desire)
		return GotoStoragePitForDropOff();
	if (best->Place != NULL)
	{
		switch (best->Type)
		{
		case FOOD_LOCATION_TYPE_FIELD:
			if (VillagerBecomesFarmer((Field*)best->Place) == true)
				return true;
			break;
		case FOOD_LOCATION_TYPE_FISH_FARM:
			if (VillagerBecomesFisherman((FishFarm*)best->Place) == true)
				return true;
			break;
		case FOOD_LOCATION_TYPE_FLOCK:
			if (VillagerBecomesShepherd((Flock*)best->Place) == true)
				return true;
			break;
		}
	}
	return false;
}

bool32_t Villager::EnterFarming(unsigned char current_state, unsigned char previous_state)
{
	if (TargetThing == NULL)
		return false;
	if (!IsStateEntryFunctionSameAs(current_state, previous_state))
	{
		GetTown();
		((Field*)TargetThing)->AddFarmer(this);
	}
	return true;
}

bool32_t Villager::ExitFarming(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state) && TargetThing != NULL)
	{
		GetTown();
		Field* field = GGame::g_game->GameLists.fields.head;
		Field* toField = (Field*)TargetThing;
		for (; field != NULL; field = field->next)
		{
			if (field == toField)
				break;
		}
		if (field != NULL)
			toField->RemoveFarmer(this);
	}
	return true;
}
