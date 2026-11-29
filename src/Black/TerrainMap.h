#ifndef BW1_DECOMP_TERRAIN_MAP_INCLUDED_H
#define BW1_DECOMP_TERRAIN_MAP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h"           /* For struct Base */
#include "TerrainMapInfo.h" /* For struct TerrainMapInfo */

#define TERRAIN_MAP_SIZE       32u
#define NUM_TERRAIN_MAP_BLOCKS (TERRAIN_MAP_SIZE * TERRAIN_MAP_SIZE)

class GTerrainMap : public Base
{
public:
	// BW1W120 00735540 BW1M119 0154b390
	void Clear();
	// BW1W120 0054bcd0
	GTerrainMap() {}
	// BW1W120 00735500 BW1M119 0154b430
	void Init();
	// BW1W120 00735570 BW1M119 0154b320
	void Init(unsigned long index);
	// BW1W120 007355a0 BW1M119 null
	float GetBlockOverlap(int x, int z, float min_x, float min_z, float max_x, float max_z);
	// BW1W120 007356e0 BW1M119 null
	void           GetInfoInRadius(TerrainMapInfo* info, int x, int z, float radius);
	TerrainMapInfo list[NUM_TERRAIN_MAP_BLOCKS]; /* 0x8 */
	TerrainMapInfo MapInfo;                      /* 0x4a008 */

	// Override methods

	// BW1W120 0054bd90 BW1M119 010b4600
	virtual ~GTerrainMap() {}
};

#endif /* BW1_DECOMP_TERRAIN_MAP_INCLUDED_H */
