#include "GameTimeConstants.h"
#include "SpellSeed.h"

#include <chlasm/AllMeshes.h>     /* For MSH_DUMMY */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "MagicInfo.h"
#include "ObjectInfo.h"
#include "OneOffSpellSeed.h"
#include "SpellSeedGraphic.h"
#include "SpellSeedInfo.h"
#include "WorshipSpellIcon.h"
#include "InterfaceStatus.h"

SpellSeed* SpellSeed::IsSpellSeed()
{
	return this;
}

char* SpellSeed::GetDebugText()
{
	return "SpellSeed:";
}

void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon = NULL;
}

const GSpellSeedInfo* SpellSeed::GetSpellSeedInfo() const
{
	return SeedInfo;
}

GMagicInfo* SpellSeed::GetMagicInfo() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

PARTICLE_TYPE SpellSeed::GetInHandParticleType() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->InHandParticleType;
}

WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() != NULL)
	{
		return Icon->GetWorshipSite();
	}
	return NULL;
}

GPlayer* SpellSeed::GetPlayer() const
{
	if (InterfaceStatus != NULL)
	{
		return InterfaceStatus->GetPlayer();
	}
	return NULL;
}

GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return InterfaceStatus;
}

float SpellSeed::GetChantNeededForSpellSeed(POWER_UP_TYPE power_up)
{
	float chant_store = ChantStore;
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate() - chant_store;
}

float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

float SpellSeed::GetPower() const
{
	float chant_store = ChantStore;
	float power = chant_store / GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->GetChantsRequiredToCreate();
	if (1.0f < power)
	{
		power = 1.0f;
	}
	return power;
}

void SpellSeed::SetWaitBeforeActive(bool wait)
{
	if (wait)
	{
		field_0x94 = 0;
		DrawnInHand = 0;
	}
	else
	{
		DrawnInHand = 1;
	}
}

MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	if (GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL)
	{
		return IMMERSION_EFFECT_TYPE_BURNING;
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand() != false;
}

uint32_t SpellSeed::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED;
}

void SpellSeed::InsertMapObject() {}

void SpellSeed::RemoveMapObject() {}

uint32_t SpellSeed::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_SPELL_SEED;
}

uint32_t SpellSeed::GetOrigin()
{
	return OBJECT_ORIGIN_MAGIC;
}

uint32_t SpellSeed::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t SpellSeed::HandShouldFeelWithMeshIntersect()
{
	return false;
}

bool SpellSeed::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t SpellSeed::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

unsigned int SpellSeed::IsInterfacePowerUpWhenInHand() const
{
	return true;
}

float SpellSeed::GetPSysPower() const
{
	return PSysPower;
}

bool32_t OneOffSpellSeed::IsEffectReceiver(EffectValues* values)
{
	return false;
}

uint32_t OneOffSpellSeed::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

void OneOffSpellSeed::SetToZero()
{
	field_0x74 = 0;
	DurationMultiplier = 1.0f;
	SeedType = SPELL_SEED_TYPE_NONE;
	PowerUp = POWER_UP_TYPE_NONE;
}

void OneOffSpellSeed::ToBeDeleted(bool32_t delete_now)
{
	if (Graphic.Get() != NULL)
	{
		Graphic->ToBeDeleted(false);
		Graphic = NULL;
	}
	MobileObject::ToBeDeleted(false);
}

const GSpellSeedInfo* OneOffSpellSeed::GetSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SeedType];
}

GMagicInfo* OneOffSpellSeed::GetMagicInfo() const
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

bool32_t OneOffSpellSeed::IsOneOffSpellAggressive(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellAggressive;
}

bool32_t OneOffSpellSeed::IsOneOffSpellCompassionate(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellCompassionate;
}

bool32_t OneOffSpellSeed::IsOneOffSpellPlayful(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellPlayful;
}

bool32_t OneOffSpellSeed::IsOneOffSpellToRestoreHealth(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellToRestoreHealth;
}

HELP_TEXT OneOffSpellSeed::GetQueryFirstEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpStartEnum;
	if (text == HELP_TEXT_NONE)
	{
		return Object::GetQueryFirstEnumText();
	}
	return text;
}

HELP_TEXT OneOffSpellSeed::GetQueryLastEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpEndEnum;
	if (text == HELP_TEXT_NONE)
	{
		return Object::GetQueryLastEnumText();
	}
	return text;
}

MESH_LIST OneOffSpellSeed::GetMesh() const
{
	return MSH_DUMMY;
}

PHYSICS_CONSTANTS_TYPE OneOffSpellSeed::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ONE_OFF_SPELL;
}

uint32_t OneOffSpellSeed::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}
