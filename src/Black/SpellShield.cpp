#include "GameTimeConstants.h"
#include "MapShieldInfo.h"
#include "SpellShield.h"

#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For LHListHead */

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameOSFile.h"
#include "Influence.h"
#include "MagicShield.h"
#include "MagicShieldInfo.h"
#include "PhysicalShield.h"
#include "PhysicsConstantsType.h" /* For PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD */
#include "Reaction.h"
#include "SpellStormAndTornado.h"
#include "Utils.h"
#include "Villager.h"

GMapShieldInfo GMapShieldInfo::Infos[MAP_SHIELD_INFO_LAST];

static LHListHead<SpellShield> Shields;

SpellShield::SpellShield()
{
	SetToZero();
}

SpellShield::SpellShield(MAGIC_TYPE type, GameThing* creator) : SpellWithObjects(type, creator)
{
	SetToZero();
}

void SpellShield::SetToZero()
{
	Shields.AddToFirst(this);
	StruckReaction = NULL;
	ShieldReaction = NULL;
	NearestTown = NULL;
}

void SpellShield::ToBeDeleted(bool32_t delete_now)
{
	Shields.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	ShieldReaction = NULL;
	SpellWithObjects::ToBeDeleted(delete_now);
	InfluenceRings.ToBeDeletedAll();
}

int SpellShield::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                             const PSysProcessInfo& process_info)
{
	GMagicShieldInfo* info = (GMagicShieldInfo*)GetMagicInfo();
	float             radius = cast_data->Radius;
	radius = min(radius, info->MaxMagnitude);
	radius = max(radius, info->MinMagnitude);
	cast_data->Radius = radius;
	int result = Spell::InitWithPos(creator, pos, cast_data, process_info);
	ShieldReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD, GetPlayer(), 0);
	ShieldReaction->Radius = radius + SPELL_SHIELD_REACTION_RADIUS_MARGIN;
	float magnitude = GetSpellMagnitude();
	NearestTown = pos.GetNearestTown(SPELL_SHIELD_NEAREST_TOWN_RANGE);
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			InfluenceRing* ring = InfluenceRing::Create(pos, player, magnitude, 1);
			if (ring != NULL)
			{
				InfluenceRings.Add(ring);
			}
		}
	}
	MapShield* mapShield = MapShield::Create(pos, this, magnitude);
	if (mapShield != NULL)
	{
		Objects.Add(mapShield);
	}
	return result;
}

uint32_t SpellShield::Process()
{
	if (StruckReaction != NULL && StruckReaction->IsAvailable() != true)
	{
		StruckReaction = NULL;
	}
	return SpellWithObjects::Process();
}

void SpellShield::UpdateStruckReaction()
{
	if (StruckReaction == NULL)
	{
		StruckReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_STRUCK, GetPlayer(), 0);
	}
	else
	{
		StruckReaction->GameTurnStarted = GGame::g_game->data.GameTurn;
	}
}

void SpellShield::SetUpDestroyedReaction()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_SHIELD);
	ShieldReaction = NULL;
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED, GetPlayer(), 0);
}

float SpellShield::CalculateCostToMaintain()
{
	GMagicShieldInfo* info = (GMagicShieldInfo*)GetMagicInfo();
	float             ratio = GetSpellMagnitude() / info->BaseMagnitude;
	return Spell::CalculateCostToMaintain() * (ratio * ratio);
}

GMagicInfo* SpellShield::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

void SpellShield::AddVillagerToShieldReaction(Villager* villager)
{
	if (ShieldReaction != NULL)
	{
		ShieldReaction->ReactingLivings.Push(villager);
	}
}

Spell* SpellShield::IsPointInAShield(const MapCoords& pos, SHIELD_TYPE type)
{
	for (SpellShield* shield = Shields.head; shield != NULL; shield = shield->next)
	{
		if (shield->IsAvailable() == true)
		{
			int shieldType = 0;
			if (shield->magic_type == MAGIC_TYPE_SHIELD)
			{
				shieldType = SHIELD_TYPE_MAGIC;
			}
			else if (shield->magic_type == MAGIC_TYPE_PHYSICAL_SHIELD)
			{
				shieldType = SHIELD_TYPE_PHYSICAL;
			}
			if ((shieldType | type) != 0)
			{
				float distance = GUtils::GetDistanceInMetres(shield->field_0xc0, pos);
				if (shield->Get2DRadius() > distance)
				{
					return shield;
				}
			}
		}
	}
	return NULL;
}

bool32_t SpellShield::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadSafe(InfluenceRings);
		file.ReadPtr((GameThing**)&StruckReaction);
		file.ReadPtr((GameThing**)&ShieldReaction);
		return true;
	}
	return false;
}

bool32_t SpellShield::Save(GameOSFile& file)
{
	if (SpellWithObjects::Save(file))
	{
		file.WriteSafe(InfluenceRings);
		file.WritePtr(StruckReaction);
		file.WritePtr(ShieldReaction);
		return true;
	}
	return false;
}

bool32_t SpellShield::IsUnder(MapCoords& pos, float extra_distance)
{
	float radius = GetRadius() - extra_distance;
	if (GUtils::GetDistanceInMetres(pos, SpellCastPos) < radius)
	{
		return true;
	}
	return false;
}

uint32_t MagicShield::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_SHIELD;
}

uint32_t PhysicalShield::GetSaveType()
{
	return GAME_THING_TYPE_PHYSICAL_SHIELD;
}

bool PhysicalShield::GetAlwaysRemainsInPhysicsInternalSystem()
{
	return true;
}

SpellShield* SpellShield::IsSpellShield()
{
	return this;
}

float SpellShield::GetRadius()
{
	return Get2DRadius();
}

float SpellShield::Get2DRadius()
{
	return GetSpellMagnitude();
}

char* SpellShield::GetDebugText()
{
	return "SpellShield:";
}

void SpellShield::CloseDown()
{
	SpellWithObjects::CloseDown();
}

MapShield::MapShield() : spell(NULL), SpellInfo(NULL)
{
	SetToZero();
}

void MapShield::SetToZero()
{
	spell = NULL;
	SpellInfo = NULL;
}

MagicShield::MagicShield() {}

PhysicalShield::PhysicalShield()
{
	SetToZero();
}

void MapShield::ToBeDeleted(bool32_t delete_now)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		GGame::g_game->GameLists.MapShields.Remove(this);
	}
	Object::ToBeDeleted(delete_now);
}

GPlayer* MapShield::GetPlayer()
{
	if (spell != NULL)
	{
		return spell->GetPlayer();
	}
	return GameThing::GetPlayer();
}

bool32_t MapShield::Load(GameOSFile& file)
{
	if (Fixed::Load(file))
	{
		file.ReadPtr((GameThing**)&spell);
		file.ReadInfo((const GBaseInfo**)&SpellInfo);
		return true;
	}
	return false;
}

bool32_t MapShield::Save(GameOSFile& file)
{
	if (Fixed::Save(file))
	{
		file.WritePtr(spell);
		file.WriteInfo(SpellInfo);
		return true;
	}
	return false;
}

bool32_t MapShield::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

bool32_t MapShield::HandShouldFeelWithMeshIntersect()
{
	return false;
}

uint32_t MapShield::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

uint32_t MapShield::GetSaveType()
{
	return GAME_THING_TYPE_UNUSED_000;
}

float MapShield::GetTopPos()
{
	return 0.0f;
}

bool MapShield::ShouldPhysicsRaiseObjectUntilNotIntersectingThis(Object* object)
{
	return false;
}

bool32_t MapShield::CanBecomeAPhysicsObject()
{
	return false;
}

char* MapShield::GetDebugText()
{
	return "MapShield";
}

bool32_t MagicShield::Load(GameOSFile& file)
{
	return MapShield::Load(file) != false;
}

bool32_t MagicShield::Save(GameOSFile& file)
{
	return MapShield::Save(file) != false;
}

LH3DObject::ObjectType MagicShield::Get3DType()
{
	return Object::Get3DType();
}

void MagicShield::ProcessShield() {}

void MagicShield::DrawShield() {}

bool32_t MagicShield::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

bool MagicShield::InteractsWithPhysicsObjects()
{
	return false;
}

char* MagicShield::GetDebugText()
{
	return "MagicShield:";
}

LH3DObject::ObjectType PhysicalShield::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

float PhysicalShield::ApplyEffect(EffectValues& values, int param_2)
{
	return Object::ApplyEffect(values, param_2);
}

uint32_t PhysicalShield::DestroyedByEffect(GPlayer* player, float damage)
{
	return Object::DestroyedByEffect(player, damage);
}

void PhysicalShield::Draw() {}

bool PhysicalShield::InteractsWithPhysicsObjects()
{
	return true;
}

PHYSICS_CONSTANTS_TYPE PhysicalShield::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD;
}

char* PhysicalShield::GetDebugText()
{
	return "PhysicalShield:";
}

void MagicShield::Draw() {}

float SpellStormAndTornado::GetRadius()
{
	return Get2DRadius();
}

float SpellStormAndTornado::Get2DRadius()
{
	return GetSpellMagnitude();
}

char* SpellStormAndTornado::GetDebugText()
{
	return "SpellStormAndTornado:";
}
