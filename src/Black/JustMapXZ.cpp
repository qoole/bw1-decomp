#include "MapCoords.h"

#include "CreatureExplorationMap.h" /* For EXPLORATION_MAP_REGIONS */
#include "Game.h"                   /* For GGame::g_game */
#include "Map.h"                    /* For struct MapCell, struct MapCellIterator */
#include "MapBounds.h"
#include "Utils.h" /* For GUtils::StepXZByAngle */

static float unused = 0.0f;

JustMapXZ::JustMapXZ(const MapCoords& coords)
{
	x = coords.MapX();
	z = coords.MapZ();
}

bool32_t MapBounds::Overlaps(const MapBounds& other, const MapCoords& pos, const MapCoords& other_pos) const
{
	if (Width + pos.x < other_pos.x || pos.x > other.Width + other_pos.x)
	{
		return false;
	}
	if (pos.z + Depth < other_pos.z || pos.z > other.Depth + other_pos.z)
	{
		return false;
	}
	if (Height + pos.Altitude() < other_pos.Altitude() || pos.Altitude() > other.Height + other_pos.Altitude())
	{
		return false;
	}
	return true;
}

bool32_t JustMapXZ::InBounds()
{
	return GGame::g_game->map.InBounds(x, z);
}

bool32_t JustMapXZ::InExplorationMapBounds()
{
	return x >= 0 && z >= 0 && (uint16_t)x < EXPLORATION_MAP_REGIONS && (uint16_t)z < EXPLORATION_MAP_REGIONS;
}

void JustMapXZ::StepByAngle(unsigned short angle)
{
	GUtils::StepXZByAngle(angle, &x, &z);
}

void JustMapXZ::Init(const MapCoords& coords)
{
	Init(coords.MapX(), coords.MapZ());
}

void JustWholeMapXZ::Init(const MapCoords& coords)
{
	x = coords.WholeX();
	z = coords.WholeZ();
}

void JustMapXZ::Init(MapCell* cell)
{
	x = cell->GetX();
	z = cell->GetZ();
}

MapCell* JustMapXZ::ToMap() const
{
	return GGame::g_game->map.ToMap(x, z);
}

Object* JustMapXZ::GetFirstObjectFixed() const
{
	return ToMap()->GetFirstObjectFixed();
}

Object* JustMapXZ::GetFirstObjectMobile() const
{
	return ToMap()->GetFirstObjectMobile();
}

MapCellIterator JustMapXZ::GetFirstIterator() const
{
	return ToMap()->GetFirstIterator();
}

void JustWholeMapXZ::Divide(long x_divisor, long z_divisor)
{
	if (x_divisor != 0 && z_divisor != 0)
	{
		x /= x_divisor;
		z /= z_divisor;
	}
}

void JustWholeMapXZ::Divide(long divisor)
{
	if (divisor != 0)
	{
		x /= divisor;
		z /= divisor;
	}
}

JustMapXZ JustMapXZ::operator=(const MapCoords& coords)
{
	x = coords.MapX();
	z = coords.MapZ();
	return *this;
}
