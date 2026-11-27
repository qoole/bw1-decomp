#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include "PSysEvents.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude, LH3DIsland::GetCell */

#include "Climate.h"        /* For GClimate::GetMaxRainingOrSnowing */
#include "Landscape.h"      /* For GLandscape::ConvertLandscapePointToMapCoord */
#include "Map.h"            /* For struct MapCell */
#include "MapCoords.h"      /* For struct MapCoords */
#include "Object.h"         /* For class Object */
#include "PSysAtomCore.h"   /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"    /* For class PSysManager */
#include "PSysRules.h"      /* For class LandscapeCollide */
#include "SpellEventInfo.h" /* For struct SpellEventInfo */

void LandscapeCollide::ModifyAtomCore(AtomCore* core) const
{
	LHPoint pos = core->GetLocalPos();
	core->LocalToGlobal(&pos);
	float altitude = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
	if (pos.y < altitude)
	{
		if (SendEvent)
		{
			LHPoint movement;
			core->GetLastGlobalMovement(&movement);
			SpellEventInfo info(SPELL_EVENT_TYPE_LANDSCAPE_COLLIDE, pos, movement);
			core->Collection->Manager->SpellEvent(info);
		}
		core->Collection->DeleteFromAtomList(core);
	}
}

bool EventConditionTrueOnCloseDown::ConditionTrueForCollection(AtomCollection* collection)
{
	unsigned long state = PSYS_MANAGER_STATE_CLOSE_DOWN;
	PSysManager*  manager = collection->Manager;
	return manager->IsInState(state);
}

bool EventConditionTrueWhenEnabled::ConditionTrueForCollection(AtomCollection* collection)
{
	unsigned long state = PSYS_MANAGER_STATE_ENABLED;
	PSysManager*  manager = collection->Manager;
	return manager->IsInState(state);
}

bool EC_CollectionShouldBeEmitting::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->ShouldBeEmitting;
}

bool EventConditionCollectionDelay::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() > DelayTime;
}

bool EventConditionCollectionLimitedTime::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() >= StartTime && collection->GetAge() < StopTime;
}

bool EventConditionAtomDelay::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAtomAge() > DelayTime;
}

bool EventConditionAtomNearVillagers::ConditionTrueForAtom(AtomCore* core)
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(core->GetLocalPos(), coords);
	if (coords.InBounds())
	{
		for (Object* object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, NULL); object != NULL;
		     object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, object))
		{
			if (object->IsVillager(NULL))
			{
				return true;
			}
		}
	}
	return false;
}

bool EventConditionAtomLimitedTime::ConditionTrueForAtom(AtomCore* core)
{
	float age = core->GetAtomAge();
	return age >= StartTime && age < StopTime;
}

bool EventConditionRandom::ConditionTrueForCollection(AtomCollection* collection)
{
	float random = PSysManager::PSysFloatRand(1.0f);
	return random < PSysManager::TimeStep * Freq;
}

bool EventConditionFrameTime::ConditionTrueForAtom(AtomCore* core)
{
	long frame = core->GetFrame();
	if (StopFrame == -1)
	{
		return frame >= StartFrame;
	}
	if (StartFrame == -1)
	{
		return frame <= StopFrame;
	}
	return frame >= StartFrame && frame <= StopFrame;
}

bool EventConditionParentFrameTime::ConditionTrueForCollection(AtomCollection* collection)
{
	AtomCore* parent = collection->GetParentAtom();
	if (parent == NULL)
	{
		return false;
	}
	long frame = parent->GetFrame();
	if (StopFrame == -1)
	{
		return frame >= StartFrame;
	}
	if (StartFrame == -1)
	{
		return frame <= StopFrame;
	}
	return frame >= StartFrame && frame <= StopFrame;
}

bool EventConditionAtomBelowSpeed::ConditionTrueForAtom(AtomCore* core)
{
	return core->Velocity.GetNorme() < CutOffSpeed;
}

bool EC_DeflectionInAtomsHierarchy::ConditionTrueForAtom(AtomCore* core)
{
	while (core != NULL)
	{
		if (core->HasBeenDeflected)
		{
			return true;
		}
		core = core->GetParentAtom();
	}
	return false;
}

bool EC_DeflectionInCollectionsHierarchy::ConditionTrueForCollection(AtomCollection* collection)
{
	AtomCore* core = collection->GetParentAtom();
	while (core != NULL)
	{
		if (core->HasBeenDeflected)
		{
			return true;
		}
		core = core->GetParentAtom();
	}
	return false;
}

bool EventConditionAtomInUse::ConditionTrueForAtom(AtomCore* core)
{
	return core->InUse;
}

bool EventConditionAtomHasBeenDeflected::ConditionTrueForAtom(AtomCore* core)
{
	return core->HasBeenDeflected;
}

bool EventConditionNever::ConditionTrueForCollection(AtomCollection* collection)
{
	return false;
}

bool EventConditionAtomBelowHeight::ConditionTrueForAtom(AtomCore* core)
{
	LHPoint pos;
	core->LocalToGlobal(core->GetLocalPos(), &pos);
	float altitude = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
	return pos.y - altitude - CutOffHeight < 0.0f;
}

bool EC_AtomAlphaAbove::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAlpha() > AlphaValue;
}

bool EventConditionAtomCloseWater::ConditionTrueForAtom(AtomCore* core)
{
	if (!core->HasBeenDeflected)
	{
		LHPoint pos;
		core->LocalToGlobal(core->GetLocalPos(), &pos);
		float altitude = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
		if (pos.y - altitude - CutOffHeight < 0.0f)
		{
			long      x = (long)(pos.x / MAP_COORDS_METRES_PER_CELL);
			long      z = (long)(pos.z / MAP_COORDS_METRES_PER_CELL);
			LandCell* cell = LH3DIsland::GetCell(x, z);
			if (cell == NULL || cell->IsWater())
			{
				return true;
			}
		}
	}
	return false;
}

bool EventConditionFireBallSteam::ConditionTrueForAtom(AtomCore* core)
{
	if (!core->HasBeenDeflected)
	{
		LHPoint pos = core->GetLocalPos();
		core->LocalToGlobal(&pos);
		if (GClimate::GetMaxRainingOrSnowing(pos) > 0.0f)
		{
			return true;
		}
	}
	return false;
}
