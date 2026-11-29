#ifndef BW1_DECOMP_CREATURE_VISION_STATE_INCLUDED_H
#define BW1_DECOMP_CREATURE_VISION_STATE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For struct MapCoords */

class Creature;
class GameThingWithPos;

struct CreatureInterestingThingToLookAt
{
	bool32_t          IsSet;
	uint32_t          Type;
	GameThingWithPos* Thing;
	MapCoords         coords;
	float             Priority;
	uint32_t          TurnsLookedAt;

	// Constructors

	// BW1W120 004d1b90 BW1M119 01247730
	CreatureInterestingThingToLookAt();

	// BW1W120 004d1bb0 BW1M119 012475b0
	MapCoords GetPosToLookAt();
	// BW1W120 004d1c20 BW1M119 01247480
	float CalculateDistance(Creature* creature);
	// BW1W120 004d1cb0 BW1M119 012472d0
	float CalculateOverallPriority(Creature* creature);
	// BW1W120 004d1d70 BW1M119 01247040
	void ConsiderNewObjectToLookAt(GameThingWithPos* object, Creature* creature);
	// BW1W120 004d21d0 BW1M119 01246a40
	void Process(Creature* creature);
	// BW1W120 004d1ed0 BW1M119 01246de0
	void ConsiderNewMountainsToLookAt(Creature* creature);
	// BW1W120 004d2050 BW1M119 01246b80
	void ConsiderNewWaterToLookAt(Creature* creature);
};

class CreatureVisionState : public Base
{
public:
	CreatureInterestingThingToLookAt ThingToLookAt; /* 0x8 */
	bool32_t                         SeenObjectToActOn;
	bool32_t                         LookedAtPosOfObjectToActOn;
	bool32_t                         SeenObjectToUse;
	bool32_t                         LookedAtPosOfObjectToUse;
	uint32_t                         field_0x38;
	uint32_t                         SquaresLeftToLook;
	uint32_t                         SpiralRing;
	uint32_t                         SpiralIndex;

	// Constructors

	// BW1W120 004d0340 BW1M119 0124a0e0
	CreatureVisionState();

	// Non-virtual methods

	// BW1W120 004d0390 BW1M119 inlined
	void Clear();
	// BW1W120 004d0930 BW1M119 01249900
	void CalculatePosToLookAt(unsigned short cell_x, unsigned short cell_z, MapCoords* pos);
};

#endif /* BW1_DECOMP_CREATURE_VISION_STATE_INCLUDED_H */
