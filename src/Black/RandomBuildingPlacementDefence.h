#ifndef BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H
#define BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H

#include <math.h>      /* For cos, sin */
#include <re_common.h> /* For bool32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */

#include "MapCoordsMeters.h" /* For MapCoords::MetersX */

// Forward Declares

class GameThingWithPos;

enum PLACEMENT_DEFENCE_TYPE
{
	PLACEMENT_DEFENCE_TYPE_DOUBLE_RING = 0,
	PLACEMENT_DEFENCE_TYPE_SINGLE_RING = 1,
	PLACEMENT_DEFENCE_TYPE_WALL = 2,
};

class PlacementDefence
{
public:
	PLACEMENT_DEFENCE_TYPE Type;      /* 0x0 */
	MapCoords              Pos;       /* 0x4 */
	float                  Altitude;  /* 0x10 */
	float                  Radius;    /* 0x14 */
	MapCoords              WallStart; /* 0x18 */
	MapCoords              WallEnd;   /* 0x24 */
	GameThingWithPos*      Centre;    /* 0x30 */

	// BW1W120 00d4f5a0 BW1M119 null
	static LHLinkedList<PlacementDefence*> Defences;

	// BW1W120 006e0120 BW1M119 null
	static void ProcessAll();
	// BW1W120 006e0160 BW1M119 null
	static void Create(GameThingWithPos* centre, float radius);

	// BW1W120 inlined BW1M119 null
	static void GetRadialPos(MapCoords& pos, const MapCoords& centre, float angle, float distance)
	{
		pos = centre;
		pos.SetMetersX(pos.MetersX() + cos(angle) * distance);
		pos.SetMetersZ(pos.MetersZ() + sin(angle) * distance);
	}

	// BW1W120 006e0490 BW1M119 null
	void Process();
	// BW1W120 006e04c0 BW1M119 null
	void PlaceRing(bool32_t outer);
	// BW1W120 006e06a0 BW1M119 null
	void PlaceWall();
};

#endif /* BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H */
