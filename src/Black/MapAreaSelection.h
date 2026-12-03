#ifndef BW1_DECOMP_MAP_AREA_SELECTION_INCLUDED_H
#define BW1_DECOMP_MAP_AREA_SELECTION_INCLUDED_H

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <re_common.h>                              /* For bool32_t */

#include "MapCoords.h"

class MapAreaSelection
{
public:
	LHPoint   Start;      /* 0x0 */
	LHPoint   End;        /* 0xc */
	LH3DColor Color;      /* 0x18 */
	uint32_t  field_0x1c; /* 0x1c */
	bool      HasStart;   /* 0x20 */

	// BW1W120 006475a0 BW1M119 null
	bool Select(const MapCoords& pos, bool32_t confirm, bool32_t cancel);
	// BW1W120 00647630 BW1M119 null
	void Draw();
	// BW1W120 00647670 BW1M119 null
	void ForEachCell(bool32_t (*callback)(MapCoords* coords), float step);
	// BW1W120 00647720 BW1M119 null
	LHPoint GetMin() const;
	// BW1W120 006477c0 BW1M119 null
	LHPoint GetMax() const;
	// BW1W120 00647860 BW1M119 null
	LH3DMapCoords GetMinMapCoords() const;
	// BW1W120 006478c0 BW1M119 null
	LH3DMapCoords GetMaxMapCoords() const;
	// BW1W120 00647920 BW1M119 null
	float GetWidth() const;
	// BW1W120 00647950 BW1M119 null
	float GetDepth() const;
	// BW1W120 00647980 BW1M119 null
	bool Contains(const MapCoords& pos) const;
	// BW1W120 00647a00 BW1M119 null
	static void DrawBox(const LHPoint& pos, float width, float depth, LH3DColor* color);
};

#endif /* BW1_DECOMP_MAP_AREA_SELECTION_INCLUDED_H */
