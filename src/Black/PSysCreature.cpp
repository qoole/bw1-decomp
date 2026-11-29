#include "ParticleConstants.h"

#include "GameTimeConstants.h"

#include "ColourConstants.h"

#include "HalfLifeConstants.h"

#include <chlasm/SoundAction.h>          /* For enum LHSoundAction */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Creature.h"     /* For class Creature */
#include "Creature3D.h"   /* For class LH3DCreature */
#include "Game.h"         /* For GTPointer::SetGameTurnValidated */
#include "PSysAtomCore.h" /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"  /* For class PSysManager */
#include "PSysModifiers.h"
#include "ParticleCreator.h" /* For class ParticleCreator */
#include "PSysPCreator.h"    /* For class RenderParticleCreatureRef */
#include "PSysRules.h"
#include "Spell.h"         /* For class Spell */
#include "SpellCreature.h" /* For class SpellCreature */

UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = 1;
	SoundCreatureSpell.SoftRelease = 1;
}

bool UR_CreatureSpell::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate == true)
	{
		data->FirstUpdate = false;
		if (collection->Manager->Targets.GetNumObjects() != 0)
		{
			data->Target = dynamic_cast<Creature*>(collection->Manager->Targets.TakeTargetObject());
		}
		if (data->Target.Pointer == NULL)
		{
			return false;
		}
		AtomCore* core = AtomCore::Create();
		collection->InitNewAtom(core, NextGroups);
		core->Particle = NEW(60) RenderParticleCreatureRef(data->Target.Pointer);
		core->SetLocalPos(data->Target->GetCreature3D()->GetPos());
		core->StartSound(SoundCreatureSpell);
		if (!collection->Manager->IsScriptCasting())
		{
			PSysSoundAction sound = SoundCreatureSpellCast;
			if (collection->Manager->IsCreatureCasting())
			{
				sound.Action = SOUND_SPELL_CREATURE_SPELL_CAST_BY_OTHER_CREATURE;
			}
			core->StartSound(sound);
		}
		Spell* spell = (Spell*)collection->Manager->OwnerSpell;
		if (spell != NULL)
		{
			SpellCreature* spellCreature = spell->IsSpellCreature();
			if (spellCreature != NULL)
			{
				spellCreature->GetMagicInfo();
			}
		}
	}
	data->Target.IsValid();
	if (collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		for (AtomCore* core = collection->Atoms.First; core != NULL; core = core->Next)
		{
			core->StopAllSounds();
		}
	}
	return true;
}

bool UR_CreatureSpellCompassion::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
	}
	AtomCore* parent = collection->GetParentAtom();
	if (parent == NULL)
	{
		return false;
	}
	const UR_CreatureSpell* spellRule;
	parent->Collection->FindModifier(spellRule);
	if (spellRule == NULL)
	{
		return false;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parent->Collection->GetModifierData(spellRule, spellData);
	if (spellData->Target.Pointer == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = spellData->Target->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}
	float emitRate = MaxAtoms / DieAge;
	if (emitRate <= 0.0f)
	{
		return false;
	}
	data->EmitTime += emitRate * PSysManager::TimeStep;
	if (!manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		while (data->NumEmitted < data->EmitTime && collection->Atoms.Count < MaxAtoms)
		{
			data->NumEmitted++;
			AtomCore* core = AtomCore::Create();
			collection->InitNewAtom(core, NextGroups);
			core->Particle = PCreator->CreateParticle(core);
			core->Scale *= creature3d->MeshSize;
			LHPoint pos;
			core->GetRandomSurfacePos(&pos);
			collection->GlobalToLocal(&pos);
			core->LocalPos = pos;
			LHPoint velocity;
			PSysManager::PSysRandR3(&velocity);
			velocity *= InitSpeed * creature3d->MeshSize;
			core->Velocity = velocity;
		}
	}
	AtomCore* next;
	for (AtomCore* core = collection->Atoms.First; core != NULL; core = next)
	{
		next = core->Next;
		if (core->GetAtomAge() > DieAge)
		{
			collection->DeleteFromAtomList(core);
		}
	}
	return true;
}
