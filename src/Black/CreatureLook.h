#ifndef BW1_DECOMP_CREATURE_LOOK_INCLUDED_H
#define BW1_DECOMP_CREATURE_LOOK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "MapCoords.h" /* For struct MapCoords */

#define CREATURE_LOOK_PRIORITY_MOVING_OBJECT 0.5f

// Forward Declares

class CreatureInfo;
class GameThing;

enum CREATURE_LOOK_PHASE
{
	CREATURE_LOOK_PHASE_AT_POSITION = 0,
	CREATURE_LOOK_PHASE_EN_ROUTE = 1,
	CREATURE_LOOK_PHASE_SIDE_TO_SIDE = 2,
	CREATURE_LOOK_PHASE_LAST = 3
};

struct CreatureLookState
{
	uint32_t         LookPhase;
	uint32_t         TurnsInLookPhase;
	struct MapCoords coords;
	uint32_t         GameTurn; /* 0x14 */
	float            Priority;
	float            SideLookHeading;
	float            SideLookHeadingSpeed;
	float            SideLookDistance;
	float            SideLookDistanceSpeed;
	bool32_t         LookingBackWhileRunningAway;
	uint32_t         TurnsSinceRunAwayLookSwitch;
	bool32_t         ScriptFocus;
	bool32_t         field_0x38;
	GameThing*       field_0x3c;
	LHPoint          field_0x40;

	// BW1W120 004d0b80 BW1M119 012495d0
	CreatureLookState(const CreatureInfo* info);
};
static_assert(sizeof(CreatureLookState) == 0x4c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_LOOK_INCLUDED_H */
