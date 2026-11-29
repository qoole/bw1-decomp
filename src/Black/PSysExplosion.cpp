#include "GameTimeConstants.h"
#include "PSysModifiers.h"
#include "PSysRules.h"
#include "PSysGlobal.h"
#include "Object.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

#include "GameInfo.h"          /* For GameInfo */
#include "ParticleContainer.h" /* For class GParticleContainer */
#include "PSysAtomCore.h"      /* For class AtomCollection */
#include "PSysManager.h"       /* For class PSysManager */
#include "SpellEventInfo.h"    /* For struct SpellEventInfo */

const float ExplosionSpotVisualScale = 8.0f;
const float ExplosionSmokeDuration = 4.0f;

uint32_t UR_Explosion::CollectionData::GetSaveType()
{
	return GAME_THING_TYPE_UR_EXPLOSION_COLLECTION_DATA;
}

char* UR_Explosion::CollectionData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

UR_Explosion::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	field_0x21 = false;
	SpreadDistance = 0.0f;
	NumObjectsExploded = 0;
	NumObjectsDeleted = 0;
	SmokeCreated = false;
	SpotVisualCreated = false;
	SpotVisual = NULL;
	Blocked = false;
	NeedsInit = true;
}

UR_Explosion::UR_Explosion(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	MaxObjectsToDelete = 20;
	MaxObjectsToExplode = 20;
	InitialDelay = 3.5f;
	MaxDistance = 100.0f;
	BlastSpeed = 10.0f;
	SpreadSpeed = 10.0f;
	TimeToDoEventsFor = 5.0f;
	SmokeDelay = 3.0f;
	BeamDelay = 0.0f;
}

bool UR_Explosion::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	data->Position = *collection->GetCurrentParentPos();
	data->Position.y = LH3DIsland::GetAltitude(data->Position);
	if (!data->Blocked && !collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		if (data->NeedsInit && collection->GetAge() > InitialDelay)
		{
			InitCollection(collection, data);
			data->NeedsInit = false;
		}
	}
	if (!data->Blocked && !collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		if (!data->NeedsInit && collection->GetAge() < InitialDelay + TimeToDoEventsFor)
		{
			SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, data->Position);
			collection->Manager->SpellEvent(info);
		}
		if (!data->SpotVisualCreated && collection->GetAge() > BeamDelay)
		{
			data->SpotVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Position), SPOT_VISUAL_BEAM_EXPLOSION_FX, 1.0f, 60, NULL);
			data->SpotVisualCreated = true;
		}
		if (!data->SmokeCreated && collection->GetAge() > SmokeDelay)
		{
			data->SmokeCreated = true;
			SPOT_VISUAL_TYPE type = SPOT_VISUAL_SMOKE;
			if (!MapCoords(data->Position).IsDryLand())
			{
				type = SPOT_VISUAL_STEAM;
			}
			GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Position), type, ExplosionSpotVisualScale,
				(uint16_t)GameInfo.ConvertRealWorldSecondsToGameTicks(ExplosionSmokeDuration), NULL);
		}
	}
	else
	{
		if (data->SpotVisual != NULL)
		{
			((GParticleContainer*)data->SpotVisual)->CloseDown();
			data->SpotVisual = NULL;
		}
		data->field_0x34.Clear();
	}
	UpdateCollection(collection, data);
	return true;
}

void PSysGlobal::ExplodeObjectMesh(Object* object, bool unused)
{
	ExplodeObjectMesh(object, object->Pos.GetLHPoint(), 15.0f, 3.0f, false);
}
