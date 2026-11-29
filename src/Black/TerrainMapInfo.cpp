#include "TerrainMapInfo.h"

#include "Terrain.h"
#include "TerrainMap.h"

const float TerrainMapCellSize = 10.0f;

void TerrainMapInfo::Init(uint32_t x, uint32_t z)
{
	Clear();
	uint32_t cellX = x;
	for (int i = 0; i < TERRAIN_MAP_BLOCK_SIZE; i++, cellX++)
	{
		uint32_t cellZ = z;
		for (int j = 0; j < TERRAIN_MAP_BLOCK_SIZE; j++, cellZ++)
		{
			GetInfo(Terrain::GetAtmosType(cellX, cellZ))->Add(1.0f);
		}
	}
}

void TerrainMapInfo::Clear()
{
	for (int i = 0; i < NUM_TERRAIN_MAP_TYPES; i++)
	{
		type_info[i].Value = 0.0f;
	}
}

void TerrainMapInfo::Add(TerrainMapInfo* info, float scale)
{
	for (int i = 0; i < NUM_TERRAIN_MAP_TYPES; i++)
	{
		if (info->GetInfo((ATMOS_TYPE)i)->GetValue() > 0.0f)
		{
			GetInfo((ATMOS_TYPE)i)->Add(info->GetInfo((ATMOS_TYPE)i)->GetValue() * scale);
		}
	}
}

void GTerrainMap::Init()
{
	for (uint32_t i = 0; i < NUM_TERRAIN_MAP_BLOCKS; i++)
	{
		Init(i);
	}
	MapInfo.Clear();
	MapInfo.GetInfo(ATMOS_TYPE_SEA)->Add(TERRAIN_MAP_BLOCK_SIZE * TERRAIN_MAP_BLOCK_SIZE);
}

void GTerrainMap::Clear()
{
	for (uint32_t i = 0; i < NUM_TERRAIN_MAP_BLOCKS; i++)
	{
		list[i].Clear();
	}
	MapInfo.Clear();
}

void GTerrainMap::Init(unsigned long index)
{
	list[index].Init((index / TERRAIN_MAP_SIZE) * TERRAIN_MAP_BLOCK_SIZE,
	                 (index % TERRAIN_MAP_SIZE) * TERRAIN_MAP_BLOCK_SIZE);
}

float GTerrainMap::GetBlockOverlap(int x, int z, float min_x, float min_z, float max_x, float max_z)
{
	float blockX = ((float)x * TERRAIN_MAP_BLOCK_SIZE) * TerrainMapCellSize;
	float blockZ = ((float)z * TERRAIN_MAP_BLOCK_SIZE) * TerrainMapCellSize;
	float blockSize = TerrainMapCellSize * TERRAIN_MAP_BLOCK_SIZE;
	float blockMaxX = blockSize + blockX;
	float blockMaxZ = blockSize + blockZ;
	if (min_x < blockX)
	{
		min_x = blockX;
	}
	else if (min_x > blockMaxX)
	{
		return 0.0f;
	}
	if (min_z < blockZ)
	{
		min_z = blockZ;
	}
	else if (min_z > blockMaxZ)
	{
		return 0.0f;
	}
	if (max_x > blockMaxX)
	{
		max_x = blockMaxX;
	}
	else if (max_x < blockX)
	{
		return 0.0f;
	}
	if (max_z > blockMaxZ)
	{
		max_z = blockMaxZ;
	}
	else if (max_z < blockZ)
	{
		return 0.0f;
	}
	return (max_x - min_x) * (max_z - min_z) / (TerrainMapCellSize * (TERRAIN_MAP_BLOCK_SIZE * TERRAIN_MAP_BLOCK_SIZE));
}

void GTerrainMap::GetInfoInRadius(TerrainMapInfo* info, int x, int z, float radius)
{
	float minX = (float)x * TerrainMapCellSize;
	float minZ = (float)z * TerrainMapCellSize;
	float maxX = minX + radius;
	minX -= radius;
	float maxZ = minZ + radius;
	minZ -= radius;
	int blockX = (int)(minX / TerrainMapCellSize / TERRAIN_MAP_BLOCK_SIZE);
	if (minX < 0.0f)
	{
		blockX--;
	}
	int endX = (int)(maxX / TerrainMapCellSize / TERRAIN_MAP_BLOCK_SIZE);
	int endZ = (int)(maxZ / TerrainMapCellSize / TERRAIN_MAP_BLOCK_SIZE);
	info->Clear();
	for (; blockX <= endX; blockX++)
	{
		int blockZ = (int)(minZ / TerrainMapCellSize / TERRAIN_MAP_BLOCK_SIZE);
		if (minZ < 0.0f)
		{
			blockZ--;
		}
		for (; blockZ <= endZ; blockZ++)
		{
			float overlap = GetBlockOverlap(blockX, blockZ, minX, minZ, maxX, maxZ);
			if (overlap > 0.0f)
			{
				TerrainMapInfo* blockInfo;
				int             index = blockX * TERRAIN_MAP_SIZE;
				if (index >= 0 && index < NUM_TERRAIN_MAP_BLOCKS && blockZ >= 0 && blockZ < TERRAIN_MAP_SIZE)
				{
					blockInfo = &list[index + blockZ];
				}
				else
				{
					blockInfo = &MapInfo;
				}
				info->Add(blockInfo, overlap);
			}
		}
	}
}
