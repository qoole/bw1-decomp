#include "GameTimeConstants.h"
#include "Field.h"

#include "Town.h"

#include "ColourConstants.h" /* For White */
#include "FieldInfo.h"
#include "FieldTypeInfo.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */

#include "AbodeInfo.h"
#include "Creature.h"
#include "EffectValues.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "LandFeature.h"
#include "MapCoordsMeters.h"
#include "Player.h"
#include "PSysGlobal.h"
#include "Climate.h"
#include "Pot.h"
#include "PotInfo.h"
#include "Rand.h"
#include "SpellWater.h"
#include "TribeInfo.h"
#include "Villager.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

GFieldTypeInfo GFieldTypeInfo::Infos[FIELD_INFO_TYPE_LAST];
GFieldInfo     GFieldInfo::Infos[FIELD_INFO_COUNT];

GBaseInfo* GFieldTypeInfo::GetBaseInfo(uint32_t& num_infos)
{
	num_infos = FIELD_INFO_COUNT;
	return Infos;
}

Field::Field(const MapCoords& coords, const GFieldTypeInfo* type_info, const GAbodeInfo* abode_info, Town* town,
             float y_angle, float food, int wood)
	: Abode(coords, abode_info, town, y_angle, 1.0f, food, wood)
{
	this->type_info = type_info;
	GGame::g_game->GameLists.fields.AddToFirst(this);
	this->town = town;
	if (town != NULL)
	{
		town->FieldList.Add(this);
		this->town.Get()->SetTownArea(this);
	}
	GrowthTurnOffset = GAME_RAND(64, 10);
	CropCount = 0;
	Ripeness = 0.0f;
	FoodAmount = 0.0f;
	field_0xe4 = -1.0f;
	GrowthZoomer.SetPosition(-1.0f);
	CollideData = NULL;
}

PlannedMultiMapFixed* Field::ConvertToPlanned()
{
	return NULL;
}

uint32_t Field::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t Field::IsField(Creature* creature)
{
	return true;
}

int Field::IsField()
{
	return true;
}

bool32_t Field::BenefitsFromHavingWaterSprinkledOnIt(Creature* creature)
{
	return IsFieldWhichNeedsWatering(creature);
}

bool32_t Field::CanBePoodOn(Creature* creature)
{
	return false;
}

bool32_t Field::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeGivenToVillager(Creature* creature)
{
	return false;
}

bool32_t Field::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeEatenByCreature(Creature* creature)
{
	return true;
}

bool32_t Field::CanBeSleptNextToByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::IsBeingBuilt(Creature* creature)
{
	return false;
}

bool32_t Field::NeedsRepair(Creature* creature)
{
	return false;
}

RESOURCE_TYPE Field::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

bool Field::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Field::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t Field::IsTuggable()
{
	return false;
}

bool32_t Field::IsLockedInInteract()
{
	return true;
}

bool32_t Field::CanBeHiddenIn()
{
	return false;
}

uint32_t Field::GetSaveType()
{
	return GAME_THING_TYPE_FIELD;
}

char* Field::GetDebugText()
{
	return "Field:";
}

static inline bool IsNotControlledByScript(const GameThingWithPos* thing)
{
	return ((uint16_t)~thing->Flags >> GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT_BIT) & 1;
}

bool32_t Field::CreatureMustAvoid(Creature* creature)
{
	if (creature != NULL && IsNotControlledByScript(creature) && IsOnFire())
	{
		return true;
	}
	return false;
}

void Field::ToBeDeleted(bool32_t delete_now)
{
	Abode::ToBeDeleted(delete_now);
}

Field* Field::Create(const MapCoords& coords, const GFieldTypeInfo* type_info, Town* town, float y_angle, float food,
                     int wood)
{
	MapCoords   pos = coords;
	GAbodeInfo* abode_info = &GAbodeInfo::AbodeInfos[ABODE_NUMBER_FIELD];
	if (town != NULL)
	{
		abode_info = GAbodeInfo::Find(town->GetTribe()->type, ABODE_NUMBER_FIELD);
	}
	Field* field = NEW(157) Field(pos, type_info, abode_info, town, y_angle, food, wood);
	if (field != NULL)
	{
		field->CallVirtualFunctionsForCreation(pos);
		field->Init(0, 0, 0);
	}
	return field;
}

void Field::RemoveFarmer(Villager* villager)
{
	for (LHLinkedNode<Villager*>* node = Farmers.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload == villager)
		{
			Farmers.Remove(villager);
			break;
		}
	}
	villager->TargetThing = NULL;
}

void Field::AddFarmer(Villager* villager)
{
	for (LHLinkedNode<Villager*>* node = Farmers.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload == villager)
		{
			return;
		}
	}
	Farmers.Add(villager);
}

void Field::GetFireGPHXDrawn(bool* first_drawn, bool* second_drawn, bool* third_drawn, bool* fourth_drawn)
{
	Object::GetFireGPHXDrawn(first_drawn, second_drawn, third_drawn, fourth_drawn);
	*fourth_drawn = false;
}

bool32_t Field::IsEffectReceiver(EffectValues* effect)
{
	return ValidForPlaceInHand(NULL) || effect == NULL || effect->numbers.values[EFFECT_TYPE_BURN] <= 0.0f;
}

GPlayer* Field::GetPlayer()
{
	if (town.Get() != NULL)
	{
		return town.Get()->GetPlayer();
	}
	return NULL;
}

Town* Field::GetTown()
{
	return town.Get();
}

MapCoords Field::GetRandomFieldPos()
{
	MapCoords result = Pos;
	float     dx = FIELD_RADIUS - GAME_FLOAT_RAND(356, 10.0f);
	float     dz = FIELD_RADIUS - GAME_FLOAT_RAND(357, 10.0f);
	result.SetMetersX(result.MetersX() + dx);
	result.SetMetersZ(result.MetersZ() + dz);
	return result;
}

float Field::GetMeshRadius() const
{
	return FIELD_RADIUS;
}

MapCoords Field::GetDoorPos()
{
	return Pos;
}

float Field::Get2DRadius()
{
	return FIELD_RADIUS;
}

bool32_t GFieldTypeInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != false;
}

float Field::ApplyWaterSpell(SpellWater* spell)
{
	float water;
	float result = Object::ApplyWaterSpell(spell);
	if (spell->GetPlayer() != NULL)
	{
		spell->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
			spell->GetInterfaceStatus(), DETECTED_PLAYER_ACTION_CAST_WATER_ON_CROPS, this, MAGIC_TYPE_WATER);
	}
	if (!IsOnFire())
	{
		if ((float)CropCount > type_info->MaxCrops)
		{
			if (Ripeness <= type_info->RipeGrowth)
			{
				water = type_info->GrowthPerWater;
				Ripeness += water;
				IsUnripe();
				FoodAmount += water * type_info->MaxFood / type_info->RipeGrowth;
			}
		}
		else
		{
			CropCount = (uint8_t)(type_info->MaxCrops + 1.0f);
		}
	}
	return result;
}

bool32_t Field::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

uint32_t Field::Process()
{
	Abode::Process();
	if ((GGame::g_game->data.GetGameTurn() + GrowthTurnOffset) % 10 == 0 && IsOnFire() != 1)
	{
		if ((float)CropCount >= type_info->MaxCrops && Ripeness <= type_info->RipeGrowth)
		{
			float rate = (Pos.GetAlignment() * 0.5f + 1.0f) * 2.0f;
			if (GClimate::IsRaining(Pos.GetLHPoint()))
			{
				if (Ripeness < type_info->MinGrowthToDigUp)
				{
					rate *= type_info->RainGrowthRateUnripe;
				}
				else
				{
					rate *= type_info->RainGrowthRateRipe;
				}
			}
			else if (Ripeness < type_info->MinGrowthToDigUp)
			{
				rate *= type_info->DryGrowthRateUnripe;
			}
			else
			{
				rate *= type_info->DryGrowthRateRipe;
			}
			Ripeness += rate;
			bool32_t ripe = IsUnripe();
			FoodAmount += rate * type_info->MaxFood / type_info->RipeGrowth;
			if (ripe && !IsUnripe() && GetTown() != NULL)
			{
				Town* town = GetTown();
				town->DesireDirty = true;
				town->DesireDirtyTimer = 0;
			}
		}
	}
	return true;
}

bool32_t Field::PlantCrop(const MapCoords& coords)
{
	if ((float)CropCount < type_info->MaxCrops)
	{
		CropCount++;
		return true;
	}
	return false;
}

bool32_t Field::GetPlantCropPos()
{
	return (float)CropCount < type_info->MaxCrops;
}

bool32_t Field::GetHarvestCropPos(Villager* villager, MapCoords& pos)
{
	if (Ripeness >= type_info->RipeGrowth)
	{
		pos = GetRandomFieldPos();
		return true;
	}
	return false;
}

bool32_t Field::IsTouching(const MapCoords& coords)
{
	return coords.MetersX() >= Pos.MetersX() - FIELD_RADIUS && coords.MetersX() < Pos.MetersX() + FIELD_RADIUS &&
	       coords.MetersZ() >= Pos.MetersZ() - FIELD_RADIUS && coords.MetersZ() < Pos.MetersZ() + FIELD_RADIUS;
}

MapCoords Field::GetArrivePos()
{
	return Pos;
}

int Field::GetFieldActivity(int activity)
{
	if (GetPercentFull() < 1.0f)
	{
		return FIELD_ACTIVITY_BUILDING;
	}
	if (Ripeness >= type_info->MinGrowthToDigUp)
	{
		return FIELD_ACTIVITY_FARMING;
	}
	return FIELD_ACTIVITY_NONE;
}

float Field::GetDesireToBeFarmed()
{
	if (fire_effect.Get() != NULL || IsFunctional() != 1)
	{
		return 0.0f;
	}
	float farmerRatio = (float)Farmers.count / (float)type_info->Capacity;
	if (farmerRatio >= 1.0f)
	{
		farmerRatio = 1.0f;
	}
	float room = 1.0f - farmerRatio;
	float percentFull;
	if (GetPercentFull() < 1.0f)
	{
		percentFull = GetPercentFull();
	}
	else
	{
		percentFull = 1.0f;
	}
	int activity = GetFieldActivity(0);
	if (activity == FIELD_ACTIVITY_FARMING)
	{
		return Ripeness >= type_info->RipeGrowth ? room : 0.0f;
	}
	if (activity == FIELD_ACTIVITY_BUILDING)
	{
		return (1.0f - percentFull) * room * room * room;
	}
	return 0.0f;
}

float Field::GetPercentFull()
{
	return (float)CropCount / type_info->MaxCrops;
}

uint32_t Field::RemoveFood(float amount)
{
	if (FoodAmount != 0.0f && (float)CropCount >= type_info->MaxCrops)
	{
		uint32_t taken = (long)amount;
		uint32_t wanted = taken;
		if (Ripeness < type_info->RipeGrowth)
		{
			wanted = (long)(amount * type_info->UnripeFoodMultiplier + taken);
		}
		if ((float)wanted >= FoodAmount)
		{
			SetTemperature(0.0f, NULL);
			if (GetTown() != NULL)
			{
				Town* town = GetTown();
				town->DesireDirty = true;
				town->DesireDirtyTimer = 0;
			}
			if (Ripeness < type_info->RipeGrowth)
			{
				FoodAmount = 0.0f;
				return (long)(amount * type_info->UnripeFoodMultiplier);
			}
			uint32_t remaining = (long)FoodAmount;
			FoodAmount = 0.0f;
			CropCount = 0;
			Ripeness = 0.0f;
			return remaining;
		}
		FoodAmount -= (float)wanted;
		return taken;
	}
	return 0;
}

float Field::GetFoodValue()
{
	if (Ripeness < type_info->RipeGrowth)
	{
		return 0.0f;
	}
	return FoodAmount;
}

bool32_t Field::IsUnripe()
{
	return Ripeness >= type_info->RipeGrowth;
}

bool32_t Field::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 1.0f;
}

bool32_t Field::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

bool32_t Field::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	PSysGlobal::StopMultiPickup(status);
	return true;
}

bool32_t Field::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	unsigned long amount = (unsigned long)type_info->FoodPerPickUp;
	Pot*          pot =
		Pot::Create(Pos, &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD], amount, NULL, GetTown(), false, 0.0f, 1.0f, false);
	if (pot != NULL)
	{
		status->PlaceObjectInMagicHand(pot);
	}
	RemoveFood((float)amount);
	return false;
}

uint32_t Field::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() == villager->GetPlayer())
	{
		return IsBuilt() == true ? VILLAGER_DISCIPLE_FARMER : VILLAGER_DISCIPLE_BUILDER;
	}
	return VILLAGER_DISCIPLE_NONE;
}

bool32_t Field::CanBeDestroyedBySpell(Spell* spell)
{
	return false;
}

uint32_t Field::GetOverwriteInteractableToolTip()
{
	return HELP_TEXT_TOOLTIP_PICK_UP;
}

uint32_t Field::DestroyedByEffect(GPlayer* player, float damage)
{
	ClearCrops();
	if (fire_effect.Get() != NULL)
	{
		fire_effect.Get()->ToBeDeleted(false);
	}
	return true;
}

void Field::ClearCrops()
{
	CropCount = 0;
	Ripeness = 0.0f;
	FoodAmount = 0.0f;
	SetTemperature(0.0f, NULL);
}

float Field::ReduceLifeDueToBurning(float amount, GPlayer* player)
{
	RemoveFood(amount * type_info->MaxFood);
	return 1.0f;
}

float Field::GetPercentFullWithFood()
{
	return FoodAmount / type_info->MaxFood;
}

float Field::ReduceLife(float value, GPlayer* player)
{
	return GetLife();
}

bool32_t Field::Built()
{
	bool32_t built = Abode::Built();
	RequestChangeTexture(this);
	return built;
}
