#ifndef BW1_DECOMP_CELL_BOX_INCLUDED_H
#define BW1_DECOMP_CELL_BOX_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For class LHLinkedList */

#include "MapCoords.h" /* For struct MapCoords */

#define CELL_BOX_HEIGHT              20.0f
#define CELL_BOX_SHADE_STEP          0x10
#define CELL_BOX_CIRCLE_MIN_SEGMENTS 60.0f
#define CELL_BOX_CIRCLE_HEIGHT       2.0f

enum CELL_BOX_TYPE
{
	CELL_BOX_TYPE_BOX,
	CELL_BOX_TYPE_CIRCLE,
};

class CellBox
{
public:
	// BW1W120 00cc5f20 BW1M119 null
	static LHLinkedList<CellBox*> Boxes;
	// BW1W120 00cc5f28 BW1M119 null
	static uint8_t NextShade;

	MapCoords Pos; /* 0x0 */
	float     Radius;
	LHPoint   Min;
	LHPoint   Max;
	LH3DColor Colour;
	uint8_t   Type;

	// BW1W120 00512360 BW1M119 null
	CellBox(const MapCoords& pos);
	// BW1W120 005124b0 BW1M119 null
	CellBox(const MapCoords& pos, const LH3DColor& colour);
	// BW1W120 00512600 BW1M119 null
	CellBox(const MapCoords& pos, float radius);

	// BW1W120 00512300 BW1M119 null
	static void DrawAll();

	// BW1W120 005126f0 BW1M119 null
	void DrawBox();
	// BW1W120 00512700 BW1M119 null
	void DrawCircle();
};

#endif /* BW1_DECOMP_CELL_BOX_INCLUDED_H */
