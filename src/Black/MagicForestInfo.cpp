#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

static float unused[2];

#include "MagicForestInfo.h"

#include "MapCoords.h"
#include "Object.h"
#include "SpellForest.h"
#include "Utils.h"

Spell* GMagicForestInfo::AllocSpell(GameThing* caster) const
{
	return NEW(14) SpellForest(MagicType, caster);
}

bool32_t GMagicForestInfo::IsClearForForestSpell(const MapCoords& coords)
{
	for (Object* object = coords.FindType(OBJECT_TYPE_ABODE, NULL); object != NULL;
	     object = coords.FindType(OBJECT_TYPE_ABODE, object))
	{
		MapCoords pos;
		object->GetDefaultFireCentrePos(&pos);
		float distance = GUtils::GetDistanceInMetres(coords, pos);
		if (object->Get2DRadius() > distance)
		{
			return false;
		}
	}
	return true;
}

bool32_t GMagicForestInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	if (coords.InBounds() && coords.IsLand() && IsClearForForestSpell(coords) && SpellForest::ValidPlaceForTree(coords))
	{
		return true;
	}
	return false;
}
