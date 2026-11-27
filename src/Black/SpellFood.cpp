static float unused[2];

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include "SpellResource.h"
#include "SpellWater.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <Lionhead/LH3DLib/development/Water.h>      /* For class GWater */
#include "GameOSFile.h"                              /* For class GameOSFile */
#include "Landscape.h"                               /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "MagicResourceInfo.h"                       /* For class GMagicResourceInfo */
#include "MagicWaterInfo.h"                          /* For class GMagicWaterInfo */
#include "Map.h"                                     /* For struct SafeMapCellIterator */
#include "MapCoords.h"                               /* For struct MapCoords */
#include "Object.h"                                  /* For class Object */
#include "Player.h"                                  /* For class GPlayer */
#include "Pot.h"                                     /* For Pot::AddResourceToPos */
#include "Rand.h"                                    /* For GAME_RAND, GAME_FLOAT_RAND */
#include "Reaction.h"                                /* For class Reaction */
#include "SpellEventInfo.h"                          /* For struct SpellEventInfo */
#include "Utils.h"                                   /* For GUtils::Spiral */
#include <math.h>

// BW1W120 00724ce0 BW1M119 inlined
static uint32_t AddFoodToPos(const MapCoords& coords, GameThing* creator, uint32_t amount, bool poisoned,
                             bool speed_up);
// BW1W120 00724d30 BW1M119 inlined
static uint32_t AddWoodToPos(const MapCoords& coords, GameThing* creator, uint32_t amount);
// Inliner IL size: 192
// BW1W120 inlined BW1M119 inlined
static inline void AddRipple(const LHPoint& pos, float growth, float angle, unsigned long colour);

GMagicResourceInfo* SpellResource::GetMagicInfo() const
{
	return (GMagicResourceInfo*)GMagicInfo::Infos[magic_type];
}

void SpellResource::SetToZero()
{
	HasCast = false;
}

bool SpellResource::HasEnoughChantsAndLifeForRecast()
{
	float               life = Life;
	GMagicResourceInfo* magicInfo = GetMagicInfo();
	float               cost = (float)(magicInfo->CostPerUnit * GetMagicInfo()->FirstAmount);
	if (cost > life)
	{
		return false;
	}
	return true;
}

static uint32_t AddFoodToPos(const MapCoords& coords, GameThing* creator, uint32_t amount, bool poisoned, bool speed_up)
{
	if (creator == NULL)
	{
		return 0;
	}
	GInterfaceStatus* status = NULL;
	if (creator->GetPlayer() != NULL)
	{
		status = creator->GetPlayer()->GetLeaderInterfaceStatus();
	}
	return Pot::AddResourceToPos(coords, status, RESOURCE_TYPE_FOOD, amount, poisoned, speed_up);
}

static uint32_t AddWoodToPos(const MapCoords& coords, GameThing* creator, uint32_t amount)
{
	if (creator == NULL)
	{
		return 0;
	}
	GInterfaceStatus* status = NULL;
	if (creator->GetPlayer() != NULL)
	{
		status = creator->GetPlayer()->GetLeaderInterfaceStatus();
	}
	return Pot::AddResourceToPos(coords, status, RESOURCE_TYPE_WOOD, amount, false, false);
}

bool32_t SpellResource::SpellEvent(const SpellEventInfo& info)
{
	bool32_t result = Spell::SpellEvent(info);
	if (info.Type != SPELL_EVENT_TYPE_NO_EFFECT && !ClosedDown)
	{
		GMagicResourceInfo* magicInfo = GetMagicInfo();
		MapCoords           coords;
		GLandscape::ConvertLandscapePointToMapCoord(info.Pos, coords);
		uint32_t amount = !HasCast ? magicInfo->FirstAmount : magicInfo->RecastAmount;
		PayFor((float)(magicInfo->CostPerUnit * amount), false);
		HasCast = true;
		if (coords.InBounds() && coords.IsDryLand() && GetSpellStrength() > 0.0f)
		{
			uint32_t total = (uint32_t)(GetTribalPower() * amount);
			if (magicInfo->ResourceType == RESOURCE_TYPE_FOOD)
			{
				AddFoodToPos(coords, this, total, false, magicInfo->SpeedUp == true);
			}
			else
			{
				AddWoodToPos(coords, this, total);
			}
		}
	}
	return result;
}

GMagicWaterInfo* SpellWater::GetMagicInfo()
{
	return (GMagicWaterInfo*)Spell::GetMagicInfo();
}

void SpellWater::SetToZero()
{
	LastRippleTime = 0.0f;
	PuttingOutFireReaction = NULL;
}

static inline void AddRipple(const LHPoint& pos, float growth, float angle, unsigned long colour)
{
	for (uint32_t circleIndex = 0; circleIndex < GWATER_MAX_CIRCLES; circleIndex++)
	{
		if (GWater::g_circle[circleIndex].IsValid())
		{
			continue;
		}
		GWater::g_circle[circleIndex].SetValid(true);
		GWater::g_circle[circleIndex].Pos = pos;
		GWater::g_circle[circleIndex].Growth = growth;
		GWater::g_circle[circleIndex].Age = 0;
		GWater::g_circle[circleIndex].Size = 1.0f;
		GWater::g_circle[circleIndex].Aspect = 1.0f;
		GWater::g_circle[circleIndex].Frame = SPELL_WATER_RIPPLE_FRAME;
		GWater::g_circle[circleIndex].Angle = angle;
		GWater::g_circle[circleIndex].Colour = colour;
		GWater::g_circle[circleIndex].AgeSpeed = 1.0f;
		GWater::g_count_activated_circle++;
		return;
	}
}

uint32_t SpellWater::Process()
{
	uint32_t result = Spell::Process();
	if (PuttingOutFireReaction != NULL && PuttingOutFireReaction->IsAvailable() != true)
	{
		PuttingOutFireReaction = NULL;
	}
	if (!ClosedDown)
	{
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(SpellCastPos, pos);
		float   radius = GAME_FLOAT_RAND(172, GetMagicInfo()->GetConeRadius()) * SPELL_WATER_CONE_RADIUS_SCALE +
		                 SPELL_WATER_CONE_RADIUS_MIN;
		float   angle = GAME_FLOAT_RAND(173, TWO_PI);
		LHPoint offset(cosf(angle), 0.0f, sinf(angle));
		offset.x *= radius;
		offset.z *= radius;
		pos += offset;
		pos.y = LH3DIsland::GetAltitude(pos) + SPELL_WATER_DROP_HEIGHT;
		SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, pos);
		SpellEvent(info);

		MapCoords centre;
		GLandscape::ConvertLandscapePointToMapCoord(pos, centre);
		MapCoords cell = centre;
		long      spiralX = 1;
		long      spiralZ = 1;
		for (int i = 0; i < SPELL_WATER_SPIRAL_CELLS; i++)
		{
			for (SafeMapCellIterator it = cell.GetFirstSafeIterator(); it.object != NULL;)
			{
				Object* object = it.object;
				float   distance = object->Pos.GetDistance(centre) - object->GetRadius();
				if (GetPower() * SPELL_WATER_POWER_RADIUS > distance)
				{
					it.object->ApplyWaterSpell(this);
				}
				it.object = it.next;
				if (it.next != NULL)
				{
					it.next = it.next->GetMapChild(*it.cell);
				}
				it.SafeMoveToMobileObsIfNeededAndPoss();
			}
			cell += *GUtils::Spiral(spiralX, spiralZ);
		}

		if (TimeActive - LastRippleTime > GetMagicInfo()->GetRippleEvery())
		{
			LastRippleTime = TimeActive;
			unsigned long colours[SPELL_WATER_RIPPLE_COLOURS] = {0xff80cbc5, 0xff8599c5, 0xffba97b2, 0xffb9ca86,
			                                                     0xffbd9c8a};
			AddRipple(pos, GetMagicInfo()->GetSplashScale(), GAME_FLOAT_RAND(209, TWO_PI),
			          colours[GAME_RAND(209, SPELL_WATER_RIPPLE_COLOURS)]);
		}
	}
	return result;
}

bool32_t SpellResource::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(HasCast);
		return true;
	}
	return false;
}

bool32_t SpellResource::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(HasCast);
		return true;
	}
	return false;
}

bool32_t SpellWater::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(LastRippleTime);
		return true;
	}
	return false;
}

bool32_t SpellWater::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(LastRippleTime);
		return true;
	}
	return false;
}
