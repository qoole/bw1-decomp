#ifndef BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H
#define BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h"           /* For struct GBaseInfo */
#include "TerrainMapTypeInfo.h" /* For struct TerrainMapTypeInfo */

// Forward Declares

class Base;
enum ATMOS_TYPE;

#define NUM_TERRAIN_MAP_TYPES  14
#define TERRAIN_MAP_BLOCK_SIZE 16

class TerrainMapInfo : public GBaseInfo
{
public:
	TerrainMapTypeInfo type_info[NUM_TERRAIN_MAP_TYPES]; /* 0x10 */

	// Override methods

	// BW1W120 0054bd80 BW1M119 0136d370
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// Constructors

	// BW1W120 inlined BW1M119 0149b1b0
	TerrainMapInfo() {}

	// BW1W120 007354a0 BW1M119 0154b530
	void Clear();
	// BW1W120 00735440 BW1M119 0154b5a0
	void Init(uint32_t x, uint32_t z);
	// BW1W120 007354c0 BW1M119 null
	void Add(TerrainMapInfo* info, float scale);
	// BW1W120 inlined BW1M119 0154b4e0
	TerrainMapTypeInfo* GetInfo(ATMOS_TYPE type) { return &type_info[type]; }
};

#endif /* BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H */
