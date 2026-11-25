#include "TerrainMaterialInfo.h"
#include "GameTimeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include "Climate.h"
#include "MapCoords.h"
#include "Terrain.h"

GTerrainMaterialInfo GTerrainMaterialInfo::Infos[TERRAIN_MATERIAL_TYPE_LAST];

ATMOS_TYPE Terrain::GetAtmosType(uint16_t x, uint16_t z)
{
	LandCell* cell = LH3DIsland::GetCell(x, z);
	if (cell != NULL)
	{
		return (ATMOS_TYPE)cell->GetSoundIndex();
	}
	return ATMOS_TYPE_SEA;
}

GTerrainMaterialInfo* Terrain::GetMaterialInfo(uint16_t x, uint16_t z)
{
	int type = GetTerrainMaterial(x, z);
	if (type > TERRAIN_MATERIAL_TYPE_LAST)
	{
		type = TERRAIN_MATERIAL_TYPE_NONE;
	}
	return &GTerrainMaterialInfo::Infos[type];
}

float Terrain::GetMaterialField0x18(uint16_t x, uint16_t z)
{
	return GetMaterialInfo(x, z)->field_0x18;
}

int Terrain::GetTerrainMaterial(uint16_t x, uint16_t z)
{
	if (GClimate::GetSnow(MapCoords(x, z).GetLHPoint()) >= 27.0f)
	{
		return TERRAIN_MATERIAL_TYPE_SNOW;
	}
	int type = LH3DIsland::GetTerrainMaterial(x, z);
	if (type == TERRAIN_MATERIAL_TYPE_NONE)
	{
		type = TERRAIN_MATERIAL_TYPE_DEEP_WATER;
	}
	return type;
}

uint32_t Terrain::GetMaterialField0x14(const MapCoords& coords)
{
	return GetMaterialInfo(coords.MapX(), coords.MapZ())->field_0x14;
}
