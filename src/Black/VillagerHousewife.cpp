#include "TimerConstants.h"
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "Villager.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>        /* For TWO_PI */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For enum LH_SAMPLE_PLAY_TYPE */
#include <chlasm/GStates.h>                               /* For enum VILLAGER_STATES */

#include "Abode.h"
#include "AbodeInfo.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameStats.h"
#include "Player.h"
#include "Rand.h"
#include "SafeDisc.h" /* For SafeDiscRecord, CHECK_PROTECTION_MARKER */
#include "SoundTag.h"
#include "StoragePit.h"
#include "Town.h"
#include "TribeInfo.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"
#include "WinCondition.h"

#if defined(VERSION_BW1W100)
static SafeDiscRecord Record = {
	/* Seed */ {{0x59, 0x53, 0x7b, 0x47, 0x69, 0x20, 0x0f, 0x47, 0xb2, 0x32, 0x87, 0x8e,
                 0xeb, 0xf6, 0x1e, 0xd6, 0x65, 0x4d, 0xed, 0x1d, 0xbd, 0xa0, 0x68, 0x65}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x6a, // runtime value
	/* Unk1 */ {0x47, 0x5f, 0xf4, 0xc9, 0x9a, 0xda, 0x3b, 0x20, 0xfe, 0x45, 0x83, 0x7b, 0x41, 0xd1, 0xca, 0xd2,
                0x94, 0x4c, 0x12, 0xcc, 0xe4, 0xe8, 0x59, 0xf3, 0x3a, 0x43, 0xa1, 0xba, 0xde, 0xf1, 0xe8},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x60, 0x97, 0x24, 0xf3, 0x04, 0xb4, 0xd4, 0x60, 0x89, 0xf4, 0x0b, 0xad, 0x53, 0xfd, 0x62, 0x65},
	/* ANext */ 0xddac424d,    // runtime value
	/* BWrapVA */ 0x24f62546,  // runtime value
	/* CDesc */ 0x6c9b2c9b,    // runtime value
	/* DRuntime */ 0xb2f4bf08, // runtime value
	/* EStatic */ 0xfb0b23b1,
	/* FStatic */ 0x4286770a,
	/* Cookie */ {0x0d, 0xa2, 0xf5, 0xc2, 0x6c}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord Record = {
	/* Seed */ {{0x85, 0x11, 0xe0, 0x59, 0x85, 0x24, 0x61, 0x59, 0x5a, 0x94, 0xbd, 0xb3,
                 0x1f, 0x54, 0xd5, 0x0d, 0x15, 0x46, 0x80, 0x67, 0x99, 0x57, 0x60, 0xc1}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa6, // runtime value
	/* Unk1 */ {0x7a, 0x20, 0x75, 0x29, 0x8c, 0x00, 0xcf, 0xac, 0x8d, 0xf0, 0x28, 0x33, 0xaf, 0xc0, 0x82, 0xb6,
                0xc0, 0xa0, 0xdc, 0xac, 0xb2, 0xb5, 0x36, 0xb7, 0xe2, 0x60, 0x90, 0x78, 0xa5, 0x1b, 0xea},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0xc3, 0xce, 0x81, 0x64, 0x57, 0xfd, 0x98, 0x0d, 0x17, 0xff, 0x70, 0x00, 0x92, 0x49, 0x46, 0xaf},
	/* ANext */ 0xdcd65a89,    // runtime value
	/* BWrapVA */ 0xb9fc363e,  // runtime value
	/* CDesc */ 0x1354f263,    // runtime value
	/* DRuntime */ 0x6d9af446, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x22394e82,
	/* Cookie */ {0x07, 0xd9, 0xa1, 0x7a, 0x8c}, // runtime value
	/* Unk3 */ {0xea, 0x81, 0xd4, 0x5f, 0x07, 0x41, 0x53, 0xca},
};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord Record = {
	/* Seed */ {{0x8b, 0xc2, 0x6b, 0xff, 0xac, 0x50, 0x10, 0xf4, 0x27, 0x14, 0x87, 0x0b,
                 0x4d, 0x28, 0x1b, 0xe8, 0x77, 0x3c, 0x80, 0xdd, 0x9f, 0x50, 0x09, 0xd1}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xc2,
	/* Unk1 */ {0x64, 0xb6, 0xc6, 0xeb, 0x78, 0x3f, 0xba, 0x13, 0x9d, 0xb4, 0xaf, 0x3a, 0xa1, 0x2d, 0xa3, 0x5c,
                0xb5, 0xaa, 0x98, 0x00, 0x00, 0x00, 0x00, 0xc5, 0x58, 0x97, 0x8f, 0xae, 0xdd, 0xd8, 0x81, 0xd7,
                0xf1, 0x41, 0x75, 0x10, 0xb2, 0xc6, 0x03, 0x70, 0xc7, 0x77, 0x6a, 0x21, 0x1a, 0x36, 0x5e, 0x4a,
                0x2e, 0xbf, 0x53, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xcb, 0xdd, 0xde, 0xc7, 0x99,
                0x85, 0x8a, 0x5c, 0x83, 0x72, 0xd2, 0x15, 0x56, 0xdc, 0x3b, 0xea, 0x30, 0xa7, 0x01, 0x0d, 0x30,
                0xa7, 0x01, 0x0d, 0x58, 0xbb, 0x8e, 0x02, 0x82, 0xcf, 0x37, 0xf6},
};
#endif

// BW1W120 00762220 BW1M119 015914f0
Villager* ChildBorn(Villager& mother);

bool32_t Villager::HousewifeLookForWork()
{
	return GetAbode() != NULL;
}

bool32_t Villager::HousewifeAtHome()
{
	if (Flags & VILLAGER_FLAG_AT_HOME)
	{
		if (CheckNeededToMakeDinner() == 1)
		{
			return true;
		}
		if (CheckNeededForHouseWork() == 1)
		{
			return true;
		}
	}
	return false;
}

bool32_t Villager::CheckNeededForHouseWork()
{
	if (GetAbode()->IsEnoughFoodForDinner() != 1)
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
		return true;
	}
	if (Flags & VILLAGER_FLAG_AT_HOME)
	{
		TurnsUntilNextStateChange = 5;
		SetTopState(VILLAGER_STATE_HOUSEWIFE_DOES_HOUSEWORK);
		return true;
	}
	return false;
}

bool32_t Villager::CheckNeededToMakeDinner()
{
	Villager* villager = GetAbode()->villagers.head;
	while (villager != NULL)
	{
		if (villager->IsHungry())
		{
			if (villager->Flags & VILLAGER_FLAG_AT_HOME)
			{
				return HousewifeMakeDinner();
			}
			return GoHome();
		}
		villager = villager->next;
	}
	return false;
}

bool32_t Villager::HousewifeGotoStoragePit()
{
	if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional() && GetAbode()->IsEnoughFoodForDinner() != 1)
	{
		SetupMoveToOnFootpath(*GetStoragePit(), GetStoragePit()->GetArrivePos(),
		                      VILLAGER_STATE_HOUSEWIFE_ARRIVES_AT_STORAGE_PIT);
		return true;
	}
	GoHome();
	return true;
}

bool32_t Villager::HousewifeArrivesAtStoragePit()
{
	StoragePit* storagePit = GetStoragePit();
	if (storagePit == NULL || storagePit->IsFunctional() != 1)
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	if (!IsEnoughFoodInStoragePitForDinner())
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
		TurnsUntilNextStateChange = 1;
		return HousewifeGossipsAroundStoragePit();
	}
	uint32_t amount = GetAmountOfFoodRequiredForMeal();
	if (GetAbode() != NULL)
	{
		amount = (uint16_t)GetAbode()->CalculateFoodNeededForDinner();
	}
	if (amount > storagePit->GetResource(RESOURCE_TYPE_FOOD))
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
		TurnsUntilNextStateChange = 1;
		return HousewifeGossipsAroundStoragePit();
	}
	if (amount > 0)
	{
		return ArrivesAtStoragePitForResource(RESOURCE_TYPE_FOOD, amount,
		                                      VILLAGER_STATE_HOUSEWIFE_PICKUP_FROM_STORAGE_PIT,
		                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	if (ResourceHeld[RESOURCE_TYPE_FOOD] != 0)
	{
		SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
		                      VILLAGER_STATE_HOUSEWIFE_PICKUP_FROM_STORAGE_PIT);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::HousewifePickupFromStoragePit()
{
	if (ResourceHeld[RESOURCE_TYPE_FOOD] != 0 && GetAbode() != NULL)
	{
		SetupMoveToOnFootpath(*GetAbode(), GetAbode()->GetArrivePos(), VILLAGER_STATE_HOUSEWIFE_RETURN_HOME_WITH_FOOD);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::HousewifeReturnHomeWithFood()
{
	if (ArrivesHome() == 1)
	{
		GetAbode()->AddResource(RESOURCE_TYPE_FOOD, (short)DropFood(0), NULL, false, NULL, 0);
	}
	return true;
}

bool32_t Villager::HousewifeMakeDinner()
{
	if (GetAbode()->IsEnoughFoodForDinner() == 1)
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_SERVES_DINNER);
		return true;
	}
	SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
	return true;
}

bool32_t Villager::HousewifeServesDinner()
{
	TurnsUntilNextStateChange = (int16_t)((const GVillagerInfo*)info)->HousewifeWaits;
	SetTopState(VILLAGER_STATE_HOUSEWIFE_CLEARS_AWAY_DINNER);
	return true;
}

bool32_t Villager::HousewifeClearsAwayDinner()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange == 0)
	{
		EatFoodHeld();
		SetTopState(VILLAGER_STATE_GO_HOME);
	}
	return true;
}

bool32_t Villager::HousewifeDoesHousework()
{
	if (CheckNeededForSpecial() != 1)
	{
		TurnsUntilNextStateChange--;
		if (TurnsUntilNextStateChange == 0)
		{
			GoHome();
		}
	}
	return true;
}

bool32_t Villager::HousewifeGossipsAroundStoragePit()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange > 0)
	{
		return true;
	}
	if (GetStoragePit() == NULL || GetStoragePit()->IsFunctional() != 1)
	{
		GoHome();
	}
	if (GetAmountOfFoodRequiredForMeal() < GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD))
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
		return HousewifeGotoStoragePit();
	}
	if (CheckNeededForSpecial() == 1)
	{
		return true;
	}
	MapCoords pos = GetStoragePit()->Pos;
	float     angle = (GAME_FLOAT_RAND(271, TWO_PI));
	float     distance = GetStoragePit()->Get2DRadius() + (GAME_FLOAT_RAND(272, MetresPerMapCell * 0.5f));
	pos += GUtils::GetPosFromAngle(angle, distance);
	if (!pos.Collide((COLLIDE_TYPE)(COLLIDE_TYPE_WATER | COLLIDE_TYPE_FIXED | COLLIDE_TYPE_OFF_MAP)))
	{
		SetupMoveToOnFootpath(*GetStoragePit(), pos, VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
	}
	TurnsUntilNextStateChange = (int16_t)(((const GVillagerInfo*)info)->HousewifeGossipTime + food * 10.0f);
	return true;
}

bool32_t Villager::HousewifeStartsGivingBirth()
{
	is_pregnant = 0;
	TurnsUntilNextStateChange =
		(int16_t)(GAME_RAND(288, (uint32_t)GGameInfo::Info.ElapsedYears) + GGameInfo::Info.ElapsedYears * 0.25f + 1.0f);
	SetTopState(VILLAGER_STATE_HOUSEWIFE_GIVING_BIRTH);
	return HousewifeGivingBirth();
}

Villager* ChildBorn(Villager& mother)
{
	uint32_t random = GAME_RAND(305, 100);
	SEX_TYPE sex;
	if (!((float)random > ((const GVillagerInfo*)mother.info)->BoyGirlChance))
	{
		sex = SEX_MALE;
	}
	else
	{
		sex = SEX_FEMALE;
	}
	const GVillagerInfo* info = (const GVillagerInfo*)mother.info;
	if (sex == SEX_MALE)
	{
		info = GVillagerInfo::Find(mother.GetTribe()->type,
		                           (VILLAGER_NUMBER)(GAME_RAND(311, VILLAGER_NUMBER_LAST - 1) + 1));
		if (info == NULL)
		{
			info = (const GVillagerInfo*)mother.info;
		}
	}
	Villager* child = Villager::Create(mother.Pos, info, 1, mother.IsSkeleton());
	if (child != NULL)
	{
		if (GGame::g_game->IsMultiplayerGame() && mother.GetPlayer() != NULL)
		{
			std::map<int, WinCondition>::iterator it = mother.GetPlayer()->Conditions.find(WC_VILLAGERS_BORN_IN_TOWN);
			if (it != mother.GetPlayer()->Conditions.end())
			{
				(*it).second.Add(1);
			}
		}
		if (mother.GetAbode() != NULL)
		{
			mother.GetAbode()->AddVillagerToAbode(child);
		}
		else if (mother.GetTown() != NULL)
		{
			mother.GetTown()->AddVillagerToTown(child);
		}
		else
		{
			Villager* walker;
			for (walker = GGame::g_game->GameLists.VillagersWithoutTown.Get(); walker != NULL && walker != child;
			     walker = walker->next)
			{
			}
			if (walker == NULL)
			{
				GGame::g_game->GameLists.VillagersWithoutTown.AddToFirst(child);
			}
		}
		child->mother = &mother;
		if (mother.GetPlayer() != NULL)
		{
			mother.GetPlayer()->GetStats()->TotalBirths++;
		}
		if (mother.IsPoisoned())
		{
			child->SetPoisoned(true);
		}
		child->ChildDecideWhatToDo();
	}
#if defined(VERSION_BW1W120)
	CHECK_PROTECTION_MARKER(Record);
#endif
	return child;
}

bool32_t Villager::HousewifeGivingBirth()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange == 0)
	{
		Villager* child = ChildBorn(*this);
		if (child != NULL)
		{
			SoundTag::Create(child->Pos, SoundTag::GetRandomSample(LH_SAMPLE_G_BABYCRY_01, 10), false,
			                 LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GIVEN_BIRTH);
	}
	return true;
}

bool32_t Villager::HousewifeGivenBirth()
{
	is_pregnant = 0;
	return GoHome();
}

bool32_t Villager::HousewifeStartPicketing()
{
	return true;
}

bool32_t Villager::WillHousewifeGetPregnant(Villager* father)
{
	Abode* abode = GetAbode();
	if (IsPregnant())
	{
		return false;
	}
	if (GetTown() == NULL || abode == NULL || !IsSexuallyActive())
	{
		return false;
	}
	float    desire = GetTown()->desire.GetDesireSignificanceToVillager(TOWN_DESIRE_INFO_FOR_CHILDREN);
	uint32_t children = abode->ChildCount;
	for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
	{
		if (villager->IsPregnant() == 1)
		{
			children++;
		}
	}
	if (desire > 0.0f && ((const GAbodeInfo*)abode->info)->MaxChildrenInAbode > children)
	{
		return true;
	}
	return false;
}

bool32_t Villager::HousewifeGetsPregnant(Villager* father)
{
	is_pregnant = (int16_t)((const GVillagerInfo*)info)->TimePregnantFor;
	if (!(Flags & VILLAGER_FLAG_AT_HOME))
	{
		return GoHome();
	}
}

bool32_t Villager::HousewifeCalledToMakeDinner()
{
	uint32_t result = GVillagerStateTableInfo::Infos[(uint8_t)GetFinalState()].field_0xc4;
	if (result == 0)
	{
		if ((Flags & VILLAGER_FLAG_AT_HOME) == VILLAGER_FLAG_AT_HOME)
		{
			SetTopState(VILLAGER_STATE_HOUSEWIFE_MAKE_DINNER);
		}
		else
		{
			GoHome();
		}
	}
	return result;
}

bool32_t Villager::HousewifeAskForMeal()
{
	Villager* villager = GetAbode()->villagers.head;
	while (villager != NULL)
	{
		if (villager == this)
		{
			SetTopState(VILLAGER_STATE_HOUSEWIFE_MAKE_DINNER);
		}
		else if (villager->HousewifeCalledToMakeDinner() != 2)
		{
			TurnsUntilNextStateChange = (int16_t)((const GVillagerInfo*)info)->waitForDinner;
			SetTopState(VILLAGER_STATE_WAIT_FOR_DINNER);
			return true;
		}
		villager = villager->next;
	}
	return false;
}

bool32_t Villager::CheckSatisfyForChildren()
{
	return false;
}
