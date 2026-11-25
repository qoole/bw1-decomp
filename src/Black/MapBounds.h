#ifndef BW1_DECOMP_MAP_BOUNDS_INCLUDED_H
#define BW1_DECOMP_MAP_BOUNDS_INCLUDED_H

#include <stdint.h> /* For int32_t */

#include <re_common.h> /* For bool32_t */

// Forward Declares

struct MapCoords;

struct MapBounds
{
	int32_t Depth; /* 0x0 */
	int32_t Height;
	int32_t Width;

	// Non-virtual methods

	// BW1W120 005e17e0 BW1M119 null
	bool32_t Overlaps(const MapBounds& other, const MapCoords& pos, const MapCoords& other_pos) const;
};

#endif /* BW1_DECOMP_MAP_BOUNDS_INCLUDED_H */
