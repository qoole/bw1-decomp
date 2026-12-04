#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureReceiveSpell.h"

#include "ColourConstants.h" /* For White */

#include "Alignment.h"
#include "Creature.h"
#include "CreaturePhysical.h"
#include "Object.h"
#include "ParticleContainer.h"

enum CREATURE_RECEIVE_SPELL_STATE
{
	CREATURE_RECEIVE_SPELL_STATE_NONE = 0,
	CREATURE_RECEIVE_SPELL_STATE_BEGIN = 1,
	CREATURE_RECEIVE_SPELL_STATE_RAMP_UP = 2,
	CREATURE_RECEIVE_SPELL_STATE_ACTIVE = 3,
	CREATURE_RECEIVE_SPELL_STATE_RAMP_DOWN = 4,
};

#define CREATURE_TARGET_VISUAL_DURATION 20
#define CREATURE_TARGET_HEIGHT_ABOVE    2.0f

// BW1W120 004f4780 BW1M119 01285a30
static LHPoint GetCreatureTargetFromObject(Object* object);
// BW1W120 004f4860 BW1M119 01285970
static LHPoint GetCreatureTargetFromPos(const MapCoords& coords);

CreatureReceiveSpell::QueueData::QueueData()
{
	SpellType = 0;
	Intensity = 0;
	Caster = NULL;
}

void Creature::LastCreatureTargetPosSet(Object* object)
{
	LastCreatureTargetPosClear();
	LastCreatureTargetVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
		MapCoords(object->Pos), SPOT_VISUAL_CREATURE_TARGET, 1.0f, CREATURE_TARGET_VISUAL_DURATION, this);
	LastCreatureTarget = object;
	LastCreatureTargetPos = GetCreatureTargetFromObject(object);
	HasLastCreatureTarget = true;
}

static LHPoint GetCreatureTargetFromObject(Object* object)
{
	LHPoint target = object->Pos.GetLHPoint() + LHPoint(0.0f, CREATURE_TARGET_HEIGHT_ABOVE, 0.0f);
	target.y += object->GetHeight();
	return target;
}

void Creature::LastCreatureTargetPosSet(const MapCoords& coords)
{
	LastCreatureTargetPosClear();
	LastCreatureTargetVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
		MapCoords(coords), SPOT_VISUAL_CREATURE_TARGET, 1.0f, CREATURE_TARGET_VISUAL_DURATION, this);
	LastCreatureTargetPos = GetCreatureTargetFromPos(coords);
	HasLastCreatureTarget = true;
}

static LHPoint GetCreatureTargetFromPos(const MapCoords& coords)
{
	return coords.GetLHPoint() + LHPoint(0.0f, CREATURE_TARGET_HEIGHT_ABOVE, 0.0f);
}

void Creature::LastCreatureTargetPosClear()
{
	if (LastCreatureTargetVisual != NULL)
	{
		LastCreatureTargetVisual->CloseDown();
	}
	LastCreatureTarget = NULL;
	HasLastCreatureTarget = false;
}

void CreatureReceiveSpell::FinishSpell(int slot)
{
	TPerSpellData* spell = &data[slot];
	spell->Duration = 0;
	if (spell->State == CREATURE_RECEIVE_SPELL_STATE_ACTIVE)
	{
		spell->StartTime = 0;
	}
}

bool32_t CreatureReceiveSpell::TryFinishAllSpells()
{
	for (int slot = 0; slot < CREATURE_RECEIVE_SPELL_SLOTS; slot++)
	{
		FinishSpell(slot);
	}
	return !IsAnySpellActive();
}

bool CreatureReceiveSpell::IsAnySpellActive()
{
	for (uint32_t slot = 0; slot < CREATURE_RECEIVE_SPELL_SLOTS; slot++)
	{
		if (data[slot].State != CREATURE_RECEIVE_SPELL_STATE_NONE)
		{
			return true;
		}
	}
	return false;
}

bool32_t CreatureReceiveSpell::IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_TYPE type)
{
	return data[type].State != CREATURE_RECEIVE_SPELL_STATE_NONE;
}

bool CreatureReceiveSpell::IsQueueFull()
{
	return queueData.Size > 5;
}

inline CreatureReceiveSpell::TPerSpellData::TPerSpellData()
{
	SpellType = CREATURE_RECEIVE_SPELL_SLOTS;
	State = CREATURE_RECEIVE_SPELL_STATE_NONE;
	StartTime = 0;
	Intensity = 0.0f;
	Duration = 0;
	Caster = NULL;
}

CreatureReceiveSpell::CreatureReceiveSpell(Creature* creature)
	: creature(creature), field_0x19c(0.0f, 0.0f, 0.0f), GesturePos(0.0f, 0.0f, 0.0f), field_0x1b4(0.0f, 0.0f, 0.0f),
	  field_0x1c0(0.0f, 0.0f, 0.0f)
{
	field_0x1cc = 1.0f;
	field_0x1d0 = 0.0f;
	IsGestureAtHand = true;
	GesturePSys = NULL;
	for (int slot = 0; slot < CREATURE_RECEIVE_SPELL_SLOTS; slot++)
	{
		data[slot].SpellType = slot;
	}
}

CreatureReceiveSpell::~CreatureReceiveSpell()
{
	CtrGestureDelete();
}

float CreatureReceiveSpell::GetPhysicalHeightToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
		{
			return data[CREATURE_RECEIVE_SPELL_BIG].Intensity;
		}
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
		{
			return data[CREATURE_RECEIVE_SPELL_SMALL].Intensity;
		}
	}
	return creature->physical->Size;
}

void CreatureReceiveSpell::SetPhysicalHeightMentalLoaded(float height)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
		{
			data[CREATURE_RECEIVE_SPELL_BIG].Intensity = height;
		}
		else if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
		{
			data[CREATURE_RECEIVE_SPELL_SMALL].Intensity = height;
		}
	}
	else
	{
		creature->physical->Size = height;
	}
}

float CreatureReceiveSpell::GetPhysicalStrengthToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
		{
			return data[CREATURE_RECEIVE_SPELL_STRONG].Intensity;
		}
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
		{
			return data[CREATURE_RECEIVE_SPELL_WEAK].Intensity;
		}
	}
	return creature->physical->strength;
}

void CreatureReceiveSpell::SetPhysicalStrengthMentalLoaded(float strength)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
		{
			data[CREATURE_RECEIVE_SPELL_STRONG].Intensity = strength;
		}
		else if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
		{
			data[CREATURE_RECEIVE_SPELL_WEAK].Intensity = strength;
		}
	}
	else
	{
		creature->physical->SetStrength(strength);
	}
}

float CreatureReceiveSpell::GetAlignmentToMentalSave()
{
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
	{
		return data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity;
	}
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
	{
		return data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity;
	}
	return creature->alignment->Value;
}

void CreatureReceiveSpell::SetAlignmentMentalLoaded(float alignment)
{
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
	{
		data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity = alignment;
	}
	else if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
	{
		data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity = alignment;
	}
	else
	{
		creature->alignment->CrudeSet(alignment);
	}
}
