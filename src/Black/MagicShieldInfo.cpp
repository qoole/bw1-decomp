#include "CellSize.h"
#include "MapCellConstants.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include "MagicHealInfo.h"
#include "MagicShieldInfo.h"
#include "MagicStormAndTornadoInfo.h"

#include <math.h> /* For ceil */

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For FloatToInt */

#include "EffectValues.h"
#include "Living.h"
#include "MagicEffectInfo.h"
#include "Map.h"
#include "MapCoordsMeters.h"
#include "SpellHeal.h"
#include "SpellShield.h"
#include "SpellStormAndTornado.h"
#include "Utils.h"

Spell* GMagicShieldInfo::AllocSpell(GameThing* caster) const
{
	return NEW(14) SpellShield(GetMagicType(), caster);
}

Spell* GMagicStormAndTornadoInfo::AllocSpell(GameThing* caster) const
{
	return NEW(23) SpellStormAndTornado(GetMagicType(), caster);
}

float GMagicHealInfo::GetRadius() const
{
	return Radius;
}

bool32_t GMagicHealInfo::FindTargets(const MapCoords& coords, Spell* spell) const
{
	float radius = GetRadius();
	int   maxTargets = MaxTargets;
	if (spell != NULL)
	{
		float power = spell->GetTribalPower();
		radius *= power;
		maxTargets = FloatToInt(maxTargets * power);
	}
	int          spiralSize = (int)ceil((radius + radius) / MetresPerMapCell);
	MapCoords    pos = coords;
	int          found = 0;
	EffectValues values(GetMagicEffectInfo(), NULL, NULL);
	int          count = spiralSize * spiralSize;
	long         spiralX = 1;
	long         spiralZ = 1;
	while (count != 0 && found < maxTargets)
	{
		if (pos.InBounds() == true)
		{
			MapCell* cell = pos.ToMap();
			for (Object* object = cell->FirstObjectMobile; object != NULL && found < maxTargets;
			     object = object->GetMapChild(*cell))
			{
				if (GUtils::GetDistanceInMetres(pos, object->Pos) < radius && object->IsAvailable() == true &&
				    object->IsEffectReceiver(&values))
				{
					Living* living = dynamic_cast<Living*>(object);
					if (living != NULL && living->CanBeHealedByHealSpell() == true)
					{
						float dx = pos.MetersX() - object->Pos.MetersX();
						float dz = pos.MetersZ() - object->Pos.MetersZ();
						if (dx * dx + dz * dz < radius * radius)
						{
							found++;
							if (spell != NULL)
							{
								spell->AddTarget(object);
							}
						}
					}
				}
			}
		}
		count--;
		pos += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found != 0;
}

bool32_t GMagicHealInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	bool32_t canCast = false;
	if (MagicType >= MAGIC_TYPE_HEAL && MagicType <= MAGIC_TYPE_HEAL_PU_ONE)
	{
		canCast = FindTargets(coords, NULL);
	}
	return canCast;
}

Spell* GMagicHealInfo::AllocSpell(GameThing* caster) const
{
	return NEW(121) SpellHeal(MagicType, caster);
}
