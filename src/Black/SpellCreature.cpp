static float unused;

#include "GameTimeConstants.h"
#include "SpellCreature.h"

#include "ColourConstants.h" /* For White */
#include "ControlHand.h"
#include "Creature.h"
#include "Game.h"
#include "GameOSFile.h"
#include "GameReturns.h"
#include "HandStateGrain.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicCreatureSpellInfo.h"
#include "SpellSeed.h"

const float HandPourTime = 4.0f;

SpellCreature::SpellCreature()
{
	ResetHandPour();
}

SpellCreature::SpellCreature(MAGIC_TYPE type, GameThing* caster) : Spell(type, caster)
{
	ResetHandPour();
}

void SpellCreature::ResetHandPour()
{
	HandPourStarted = false;
}

Creature* SpellCreature::GetCreatureCastOn()
{
	return CreatureCastOn.Get();
}

int SpellCreature::InitWithObject(GameThing* caster, Object* object, SpellCastData* cast_data,
                                  const PSysProcessInfo& process_info)
{
	CreatureCastOn = dynamic_cast<Creature*>(object);
	if (Spell::InitWithObject(caster, object, cast_data, process_info) == true && CreatureCastOn.Get() != NULL)
	{
		GMagicCreatureSpellInfo* info = GetMagicInfo();
		if (MaxDuration > 0.0f)
		{
			MaxDuration = GetMaxDuration() * GetTribalPower();
		}
		CreatureCastOn->TryReceiveSpell(info->SpellType, this, GetMaxDuration());
		MaxDuration = -1.0f;
		return true;
	}
	return false;
}

uint32_t SpellCreature::Process()
{
	uint32_t result = Spell::Process();
	if (CreatureCastOn.Get() != NULL)
	{
		if (CreatureCastOn->IsAvailable() != true)
		{
			CreatureCastOn = NULL;
			CloseDown();
		}
		if (CreatureCastOn.Get() != NULL && !ClosedDown)
		{
			MiniMapActivitySet(CreatureCastOn->Pos, 0xff);
		}
	}
	PossiblyStartHandPour();
	return result;
}

void SpellCreature::PossiblyStartHandPour()
{
	if (!HandPourStarted && CreatureCastOn.Get() != NULL && SpellSeedLink != NULL &&
	    NetUnsafeIsMyInterfaceCasting() == true &&
	    GGame::g_game->MyInterface()->GetRenderHand()->HeldObject == SpellSeedLink)
	{
		HandPourStarted = true;
		float height = CreatureCastOn->GetHeight() * 0.4f;
		HandStateGrain::StartTimedPour(CreatureCastOn.Get(), HandPourTime, height, 1.0f, POUR_TYPE_ONCE);
	}
}

void SpellCreature::ProcessSpellSeed()
{
	if (SpellSeedLink != NULL && TimeActive > HandPourTime)
	{
		GInterfaceStatus* status = GetInterfaceStatus();
		GInterface*       handInterface = status->GetInterface();
		SpellSeed*        seed = status->GetSpellSeedInMagicHand();
		if (seed == SpellSeedLink)
		{
			handInterface->ApplyChangesToHand(GAME_RETURNS_REMOVE_FROM_HAND, seed, NULL);
		}
	}
	Spell::ProcessSpellSeed();
}

void SpellCreature::CloseDown()
{
	Spell::CoreCloseDown();
}

GMagicCreatureSpellInfo* SpellCreature::GetMagicInfo() const
{
	return (GMagicCreatureSpellInfo*)GMagicInfo::Infos[magic_type];
}

float SpellCreature::GetMaxDirnChangeWhenCtrCasting()
{
	return GetMagicInfo()->MaxDirnChangeWhenCtrCasting;
}

bool32_t SpellCreature::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadPtr((GameThing**)&CreatureCastOn);
		file.ReadSafe(HandPourStarted);
		return true;
	}
	return false;
}

bool32_t SpellCreature::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WritePtr(CreatureCastOn.Get());
		file.WriteSafe(HandPourStarted);
		return true;
	}
	return false;
}
