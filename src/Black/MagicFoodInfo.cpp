#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

static float unused[3];

#include "MagicResourceInfo.h"
#include "MagicWaterInfo.h"

#include "Object.h"
#include "SpellResource.h"
#include "SpellWater.h"

const float WaterSplashScale = 2.0f;
const float WaterPowerUpSplashScale = 4.0f;
const float WaterConeRadius = 6.0f;
const float WaterPowerUpConeRadius = 12.0f;
const float WaterRippleEvery = 0.1f;
const float WaterUnused = 10.0f;

inline float GetWaterUnused()
{
	return WaterUnused;
}

bool32_t GMagicResourceInfo::CanCast(Object* object, GameThing* caster) const
{
	return GMagicObjectInfo::CanCast(object->Pos, caster);
}

Spell* GMagicResourceInfo::AllocSpell(GameThing* caster) const
{
	return NEW(21) SpellResource(MagicType, caster);
}

Spell* GMagicWaterInfo::AllocSpell(GameThing* caster) const
{
	return NEW(29) SpellWater(MagicType, caster);
}

float GMagicWaterInfo::GetSplashScale() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return WaterSplashScale;
	case MAGIC_TYPE_WATER_PU_ONE:
		return WaterPowerUpSplashScale;
	default:
		return 1.0f;
	}
}

float GMagicWaterInfo::GetConeRadius() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return WaterConeRadius;
	case MAGIC_TYPE_WATER_PU_ONE:
		return WaterPowerUpConeRadius;
	default:
		return 1.0f;
	}
}

float GMagicWaterInfo::GetRippleEvery() const
{
	return WaterRippleEvery;
}
