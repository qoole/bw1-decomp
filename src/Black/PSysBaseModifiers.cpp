#include "ParticleConstants.h"
#include "PSysAtomCore.h"
#include "PSysBaseModifiers.h"
#include "PSysEvents.h"

float FloatProvider::GetValueForCollection(AtomCollection* collection)
{
	return Value;
}

AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner), Group(-1)
{
	Condition = NULL;
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Flags = 1;
}

bool AtomCollectionModifier::PossiblyModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition == NULL || Condition->ConditionAlwaysTrueForCollection() ||
	    Condition->ConditionTrueForCollection(collection) != Condition->InvertResponse)
	{
		return ModifyAtomCollection(collection);
	}
	return true;
}

bool AtomCollectionModifier::ModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition == NULL || Condition->ConditionAlwaysTrueForAtom())
	{
		GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms);
		while (!it.IsFinished())
		{
			GJDoubleLinkList<AtomCore>::Iterator next(it);
			next++;
			ModifyAtomCore(it.Current);
			it = next;
		}
	}
	else
	{
		GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms);
		while (!it.IsFinished())
		{
			GJDoubleLinkList<AtomCore>::Iterator next(it);
			next++;
			if (Condition->ConditionTrueForAtom(it.Current) != Condition->InvertResponse)
			{
				ModifyAtomCore(it.Current);
			}
			it = next;
		}
	}
	return true;
}

void AtomCollectionModifier::ModifyAtomCore(AtomCore* core) const {}
