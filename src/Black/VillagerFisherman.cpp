#include "GameTimeConstants.h"
#include "Villager.h"

#include "FishFarm.h"
#include "GameInfo.h"
#include "Rand.h"
#include "Town.h"
#include "VillagerInfo.h"

// BW1W120 0075b4c0 BW1M119 01582a20
bool32_t Villager::FishermanLookForWater()
{
	if (GetTown() != NULL)
	{
		float     score = 0.0f;
		FishFarm* fishFarm = GetTown()->FindBestFishFarm(this, &score);
		if (fishFarm != NULL)
		{
			VillagerBecomesFisherman(fishFarm);
			return true;
		}
	}
	return false;
}

// BW1W120 0075b510 BW1M119 01582930
bool32_t Villager::VillagerBecomesFisherman()
{
	if (FishermanLookForWater() == true)
	{
		MapCoords pos = ((FishFarm*)TargetThing)->GetRandomFishFarmPos();
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		return SetupMoveToOnFootpath(*fishFarm, pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING) != false;
	}
	return false;
}

// BW1W120 0075b560 BW1M119 015827d0
bool32_t Villager::VillagerBecomesFisherman(FishFarm* fish_farm)
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	TargetThing = fish_farm;
	// TODO: needs the inlined MapCoords copy constructor, which copies the altitude as a float
	MapCoords pos = MapCoords(fish_farm->GetArrivePos());
	SetupMoveToOnFootpath(*(FishFarm*)TargetThing, pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
	return true;
}

// BW1W120 0075b5d0 BW1M119 01582630
bool32_t Villager::FishermanArrivesAtFishing()
{
	FishFarm* fishFarm = (FishFarm*)TargetThing;
	if (!IsAtValidFishingPos())
	{
		MapCoords pos = fishFarm->GetArrivePos();
		SetupMoveToOnFootpath(*fishFarm, pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
		return true;
	}
	if (Pos == fishFarm->GetArrivePos())
	{
		MapCoords pos = fishFarm->GetRandomFishFarmPos();
		SetupMoveToPos(pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
		return true;
	}
	PlayAnimThenSetState(VILLAGER_STATE_FISHING, 1);
	return true;
}

// BW1W120 0075b670 BW1M119 015825b0
bool32_t Villager::IsAtValidFishingPos()
{
	FishFarm* fishFarm = (FishFarm*)TargetThing;
	if (Pos.MapX() == fishFarm->Pos.MapX() && Pos.MapZ() == fishFarm->Pos.MapZ())
	{
		return true;
	}
	return false;
}

// BW1W120 0075b6a0 BW1M119 0101dcd0
bool32_t Villager::Fishing()
{
	if (IsReadyForNewAnimation(1))
	{
		// TODO: this store is scheduled after the load of TargetThing instead of before it
		action.TurnsSinceStateChange = 0;
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		if (GAME_RAND(98, fishFarm->villagers.count) == 0.0f)
		{
			float seasonMultiplier[4] = {1.0f, 0.9f, 0.7f, 0.6f};
			float amount = (float)GetInfo()->MaxFoodCarried * 0.25f;
			float capacity = (float)GetFoodCapacity();
			if (amount * seasonMultiplier[GGameInfo::Info.GetSeason()] > capacity)
			{
				amount = (float)GetFoodCapacity();
			}
			else
			{
				amount = amount * seasonMultiplier[GGameInfo::Info.GetSeason()];
			}
			amount = GetTribalPower(TRIBE_TYPE_NORSE) * amount;
			float caught = (float)(uint32_t)amount;
			if (caught != 0.0f)
			{
				PickupFood((short)caught);
			}
			if ((float)GetFoodCapacity() < caught || GetFoodCapacity() == 0)
			{
				return GotoStoragePitForDropOff();
			}
		}
	}
	return true;
}

// BW1W120 0075b820 BW1M119 01582410
bool32_t Villager::EnterFishing(unsigned char new_state, unsigned char old_state)
{
	if (!IsStateEntryFunctionSameAs(new_state, old_state) && GetTown() != NULL)
	{
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		if (!fishFarm->villagers.IsThisInList(this))
		{
			fishFarm->AddFisherman(this);
		}
	}
	return true;
}

// BW1W120 0075b880 BW1M119 0109cae0
bool32_t Villager::ExitFishing(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state))
	{
		if (TargetThing != NULL && ((FishFarm*)TargetThing)->IsAvailable())
		{
			GetTown();
			((FishFarm*)TargetThing)->RemoveFisherman(this);
		}
		TargetThing = NULL;
	}
	return true;
}
