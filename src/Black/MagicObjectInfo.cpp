#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>

static float unused[2];

#include "MagicObjectInfo.h"

#include "MapCoords.h"

bool32_t GMagicObjectInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.IsLand() != false;
}
