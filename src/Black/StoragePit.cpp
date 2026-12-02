#include "GameTimeConstants.h"
#include "StoragePit.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "AbodeInfo.h"
#include "BuildingSite.h"
#include "Game3DObject.h"
#include "Game.h"
#include "GameOSFile.h"
#include "HelpProfile.h"
#include "InterfaceStatus.h"
#include "PhysicsObject.h"
#include "PileFood.h"
#include "PileWood.h"
#include "Player.h"
#include "PotInfo.h"
#include "Rand.h"
#include "Reaction.h"
#include "Town.h"
#include "TownDesireFlags.h"
#include "Utils.h"

StoragePit::StoragePit(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	pile_food[0] = NULL;
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		WoodPiles[i] = NULL;
	}
}

StoragePit::~StoragePit() {}

void StoragePit::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

void StoragePit::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	if (pile_food[0] != NULL && pile_food[0]->IsAvailable())
	{
		pile_food[0]->SetMultiMapFixed(NULL);
		pile_food[0]->ToBeDeleted(delete_now);
		pile_food[0] = NULL;
	}
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
		{
			WoodPiles[i]->SetMultiMapFixed(NULL);
			WoodPiles[i]->ToBeDeleted(delete_now);
			WoodPiles[i] = NULL;
		}
	}
	Abode::ToBeDeleted(delete_now);
}

void StoragePit::DeleteDependancys()
{
	if (GetTown() != NULL && GetTown()->GetStoragePit() == this)
	{
		Abode* replacement;
		for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
		{
			if ((replacement->GetInfo()->AbodeType & ABODE_TYPE_STORAGE_PIT) && replacement->IsFunctional() &&
			    this != replacement)
			{
				break;
			}
		}
		GetTown()->SetStoragePit(dynamic_cast<StoragePit*>(replacement));
	}
	Abode::DeleteDependancys();
}

StoragePit* StoragePit::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
{
	StoragePit* pit = NEW(110) StoragePit(coords, info, town, y_angle, scale, food, wood);
	if (pit != NULL)
	{
		pit->CallVirtualFunctionsForCreation(coords);
		pit->pile_food[0] = (PileFood*)Pot::Create(pit->GetResourcePos(RESOURCE_TYPE_FOOD, 0),
		                                           &GPotInfo::InfoList[POT_INFO_STORAGE_PIT_FOOD_PILE], 0, pit, NULL, 0,
		                                           pit->GetYAngle(), 1.0f, 0);
		for (uint32_t i = 0; i < MAX_WOOD_PILES; i++)
		{
			pit->WoodPiles[i] = (PileWood*)Pot::Create(pit->GetResourcePos(RESOURCE_TYPE_WOOD, i),
			                                           &GPotInfo::InfoList[POT_INFO_WOOD_PILE_1 + i], 0, pit, NULL, 0,
			                                           pit->GetYAngle(), 1.0f, 0);
		}
		pit->InitDesireFlags();
	}
	return pit;
}

void StoragePit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
}

void StoragePit::InitDesireFlags()
{
	MapCoords pos;
	pos.Clear();
	Town* town = GetTown();
	if (town != NULL)
	{
		for (int i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (town->town_desire_flags[i] != NULL)
			{
				long slot = town->town_desire_flags[i]->Slot;
				pos = GetTownDesireFlagPos(slot);
				town->town_desire_flags[i]->ActualMoveMapObject(pos);
			}
		}
	}
}

void StoragePit::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		GetTown()->SetStoragePit(this);
	}
}

uint32_t StoragePit::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                                 const MapCoords* coords, int from_other_player)
{
	if (building_site != NULL && (type == RESOURCE_TYPE_WOOD || type == RESOURCE_TYPE_ANY))
	{
		return building_site->AddResource(type, amount, status, poisoned, NULL, 0);
	}
	uint32_t added = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (uint32_t i = 0; i < MAX_FOOD_PILES && amount != 0; i++)
		{
			if (pile_food[i] == NULL)
			{
				pile_food[i] = (PileFood*)Pot::Create(GetResourcePos(RESOURCE_TYPE_FOOD, i),
				                                      &GPotInfo::InfoList[POT_INFO_STORAGE_PIT_FOOD_PILE + i], 0, this,
				                                      NULL, 0, GetYAngle(), 1.0f, 0);
				pile_food[i]->SetPoisoned(poisoned || pile_food[i]->IsPoisoned());
			}
			if (pile_food[i] != NULL && pile_food[i]->IsAvailable())
			{
				uint32_t result = pile_food[i]->JustAddResource(RESOURCE_TYPE_FOOD, amount, poisoned);
				added += result;
				amount -= result;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (uint32_t i = 0; i < MAX_WOOD_PILES && amount != 0; i++)
		{
			if (WoodPiles[i] == NULL)
			{
				WoodPiles[i] = (PileWood*)Pot::Create(GetResourcePos(RESOURCE_TYPE_WOOD, i),
				                                      &GPotInfo::InfoList[POT_INFO_WOOD_PILE_1 + i], 0, this, NULL, 0,
				                                      GetYAngle(), 1.0f, 0);
				WoodPiles[i]->SetPoisoned(poisoned || WoodPiles[i]->IsPoisoned());
			}
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
			{
				uint32_t result = WoodPiles[i]->JustAddResource(RESOURCE_TYPE_WOOD, amount, poisoned);
				added += result;
				amount -= result;
			}
		}
	}
	if (!GetResource(type) && added != 0 && GetTown() != NULL)
	{
		Town* town = GetTown();
		town->DesireDirty = true;
		town->DesireDirtyTimer = 0;
	}
	DoResourceAdding(type, added, status, poisoned, *coords, from_other_player);
	return added;
}

void StoragePit::RemovePotFromStructure(PotStructure* structure)
{
	if (pile_food[0] == structure)
	{
		uint32_t amount = structure->ResourceAmount;
		DoResourceRemoving(structure->GetResourceType(), amount, NULL, NULL);
		pile_food[0] = NULL;
	}
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		if (WoodPiles[i] == structure)
		{
			uint32_t amount = structure->ResourceAmount;
			DoResourceRemoving(structure->GetResourceType(), amount, NULL, NULL);
			WoodPiles[i] = NULL;
		}
	}
	MultiMapFixed::RemovePotFromStructure(structure);
}

int StoragePit::CalulateAmountOverMaximum(RESOURCE_TYPE type)
{
	uint32_t maximum;
	if (type == RESOURCE_TYPE_WOOD)
	{
		maximum = GPotInfo::InfoList[POT_INFO_WOOD_PILE_1].MaxResource * MAX_WOOD_PILES;
	}
	else
	{
		maximum = GPotInfo::InfoList[POT_INFO_STORAGE_PIT_FOOD_PILE].MaxResource;
	}
	return GetResource(type) - maximum;
}

uint32_t StoragePit::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	uint32_t removed = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (int i = MAX_FOOD_PILES - 1; i >= 0; i--)
		{
			if (amount == 0)
			{
				break;
			}
			if (pile_food[i] != NULL)
			{
				uint32_t result = pile_food[i]->JustRemoveResource(RESOURCE_TYPE_FOOD, amount, NULL);
				removed += result;
				amount -= result;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = MAX_WOOD_PILES - 1; i >= 0; i--)
		{
			if (amount == 0)
			{
				break;
			}
			if (WoodPiles[i] != NULL)
			{
				uint32_t result = WoodPiles[i]->JustRemoveResource(RESOURCE_TYPE_WOOD, amount, NULL);
				removed += result;
				amount -= result;
			}
		}
	}
	if (removed != 0)
	{
		DoResourceRemoving(type, removed, status, poisoned);
	}
	return removed;
}

MapCoords StoragePit::GetResourcePos(RESOURCE_TYPE type, uint32_t index)
{
	MapCoords pos;
	pos.Clear();
	if (type == RESOURCE_TYPE_FOOD)
	{
		GetSpecialPos(index + MAX_WOOD_PILES, &pos);
		return pos;
	}
	if (type == RESOURCE_TYPE_WOOD)
	{
		GetSpecialPos(index, &pos);
		return pos;
	}
	return Pos;
}

MapCoords StoragePit::GetResourceNearestEdge(RESOURCE_TYPE type, Object* object, int index)
{
	return GetArrivePos();
}

bool StoragePit::IsPoisonedResource(RESOURCE_TYPE type)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (uint32_t i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (pile_food[i] != NULL && pile_food[i]->IsAvailable() && pile_food[i]->IsPoisoned())
			{
				return true;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (uint32_t i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable() && WoodPiles[i]->IsPoisoned())
			{
				return true;
			}
		}
	}
	return false;
}

void StoragePit::SetPoisoned(bool32_t poisoned)
{
	SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned);
}

void StoragePit::SetPoisonedResource(RESOURCE_TYPE type, int poisoned)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		if (pile_food[0] != NULL && pile_food[0]->IsAvailable())
		{
			pile_food[0]->SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned || pile_food[0]->IsPoisoned());
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
			{
				WoodPiles[i]->SetPoisonedResource(RESOURCE_TYPE_WOOD, poisoned || WoodPiles[i]->IsPoisoned());
			}
		}
	}
}

bool StoragePit::IsPoisoned()
{
	return IsPoisonedResource(RESOURCE_TYPE_FOOD) || IsPoisonedResource(RESOURCE_TYPE_WOOD);
}

MapCoords StoragePit::GetTownDesireFlagPos(unsigned long index)
{
	MapCoords pos;
	pos.Clear();
	GetSpecialPos(index + STORAGE_PIT_SPECIAL_POS_DESIRE_FLAG_BASE, &pos);
	return pos;
}

void StoragePit::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

bool32_t StoragePit::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	GPlayer* player = NULL;
	if (status != NULL)
	{
		player = status->GetPlayer();
	}
	if (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
	{
		PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(object);
		if (physics != NULL)
		{
			GInterfaceStatus* physics_status = physics->status;
			if (physics_status == GGame::g_game->MyInterfaceStatus())
			{
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_6);
			}
		}
	}
	DoDeleteObjectAndTakeResource(object, status);
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_PUTTING_STUFF_IN_STORAGE_PIT, player, 1);
	return true;
}

PileResource* StoragePit::GetResourcePile(RESOURCE_TYPE type, unsigned long index)
{
	PileResource* pile;
	if (type == RESOURCE_TYPE_FOOD)
	{
		pile = pile_food[index];
	}
	else
	{
		pile = WoodPiles[index];
	}
	if (pile != NULL && !pile->IsAvailable())
	{
		return NULL;
	}
	return pile;
}

bool32_t StoragePit::DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status)
{
	if (MultiMapFixed::DoCreatureMimicAfterAddingResource(type, status))
	{
		return true;
	}
	if (type == RESOURCE_TYPE_FOOD)
	{
		status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
			&status,
			status.MultiPickupPlayer != status.GetPlayer()
				? (GAME_RAND(688, 2) ? DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_STORAGE_PIT
		                             : DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_FARM)
				: DETECTED_PLAYER_ACTION_PUT_FOOD_IN_STORAGE_PIT,
			this, MAGIC_TYPE_NONE);
	}
	else
	{
		if (status.MultiPickupPlayer != status.GetPlayer())
		{
			status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
				&status, DETECTED_PLAYER_ACTION_STEAL_WOOD_FROM_STORAGE_PIT, this, MAGIC_TYPE_NONE);
		}
		else
		{
			status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
				&status, DETECTED_PLAYER_ACTION_PUT_WOOD_IN_STORAGE_PIT, this, MAGIC_TYPE_NONE);
		}
	}
	return true;
}

bool32_t StoragePit::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtrArray((GameThing**)pile_food, MAX_FOOD_PILES);
		file.WritePtrArray((GameThing**)WoodPiles, MAX_WOOD_PILES);
		return true;
	}
	return false;
}

bool32_t StoragePit::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtrArray((GameThing**)pile_food);
		file.ReadPtrArray((GameThing**)WoodPiles);
		return true;
	}
	return false;
}

void StoragePit::StopBeingFunctional(GPlayer* player)
{
	Abode::StopBeingFunctional(player);
	if (pile_food[0] != NULL && pile_food[0]->JustGetResource(RESOURCE_TYPE_FOOD, 0, NULL))
	{
		pile_food[0]->SetupReaction();
	}
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		if (WoodPiles[i] != NULL && WoodPiles[i]->JustGetResource(RESOURCE_TYPE_WOOD, 0, NULL))
		{
			WoodPiles[i]->SetupReaction();
		}
	}
}

void StoragePit::RestartBeingFunctional()
{
	if (pile_food[0] != NULL && pile_food[0]->IsAvailable())
	{
		pile_food[0]->RemoveReaction();
	}
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
		{
			WoodPiles[i]->RemoveReaction();
		}
	}
}

uint32_t StoragePit::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state == VILLAGER_DISCIPLE_MISSIONARY)
	{
		state = VILLAGER_DISCIPLE_TRADER;
	}
	return state;
}
