#include "MapCellConstants.h" /* For MetresPerMapCell */
#include "GameTimeConstants.h"
#include "Map.h"

#include <stdio.h> /* For sprintf */

#include <Lionhead/LH3DLib/development/LH3DColor.h>  /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DLine.h>   /* For LH3DLine */
#include <Lionhead/LHLib/ver5.0/LHCollide.h>         /* For NewCollide */

#include "Citadel.h"   /* For class Citadel */
#include "Collide.h"   /* For NewCollide::Obj */
#include "Global.h"    /* For GGlobal::Global */
#include "Fixed.h"     /* For class Fixed */
#include "Game.h"      /* For GGame::g_game */
#include "GameArea.h"  /* For class GameArea */
#include "Influence.h" /* For class InfluenceRing */
#include "Object.h"    /* For class Object */
#include "Player.h"    /* For class GPlayer */
#include "Town.h"      /* For class Town */

GMap::GMap()
{
	Dirty = true;
}

GMap::~GMap()
{
	GameAreas.DeleteEach();
}

MapCell::~MapCell()
{
	while (FirstObjectMobile != NULL)
	{
		FirstObjectMobile->ToBeDeleted(false);
	}
	while (FirstObjectFixed != NULL)
	{
		FirstObjectFixed->ToBeDeleted(false);
	}
}

void MapCell::Clean()
{
	Object* object = FirstObjectFixed;
	if (object == NULL)
	{
		object = FirstObjectMobile;
	}
	if (object != NULL)
	{
		char buffer[128];
		sprintf(buffer, "Jeremy: vbad, Cell not clear -> %s", object->GetDebugText());
	}
	SetFirstObjectFixed(NULL);
	SetFirstObjectMobile(NULL);
}

void GMap::Clean()
{
	for (long x = 0; x < (long)CellExtentZx[0]; x++)
	{
		for (long z = 0; z < (long)CellExtentZx[1]; z++)
		{
			ToMap(x, z)->Clean();
		}
	}
}

bool32_t GMap::Init(unsigned long x_size, unsigned long z_size, unsigned long flags)
{
	CellExtentZx[0] = x_size;
	Dimensions[0] = x_size;
	Flags = flags;
	BlockSize[0] = MAP_COORDS_UNITS_PER_BLOCK;
	BlockSize[1] = MAP_COORDS_UNITS_PER_BLOCK;
	BlockSize[2] = MAP_COORDS_UNITS_PER_BLOCK;
	Dimensions[3] = MAP_COORDS_FRACTION_MAX + 1;
	Dimensions[2] = MAP_COORDS_FRACTION_MAX + 1;
	Dimensions[4] = MAP_COORDS_FRACTION_MAX + 1;
	CellExtentZx[1] = z_size;
	Dimensions[1] = z_size;
	BlocksPerCell = MAP_COORDS_BLOCKS_PER_CELL;
	FractionBits = MAP_COORDS_FRACTION_BITS;
	return true;
}

bool32_t MapCell::DoesObjectTypeCountAsFixed(OBJECT_TYPE type)
{
	switch (type)
	{
	case OBJECT_TYPE_ABODE:
	case OBJECT_TYPE_FOREST_TREE:
	case OBJECT_TYPE_FIREWALL_SECTION:
	case OBJECT_TYPE_CITADEL:
	case OBJECT_TYPE_TERRAIN:
	case OBJECT_TYPE_WALL_SECTION:
	case OBJECT_TYPE_FAKE_WALL_SECTION:
	case OBJECT_TYPE_BOUNDRY:
	case OBJECT_TYPE_FIELD:
	case OBJECT_TYPE_FEATURE:
	case OBJECT_TYPE_POT:
	case OBJECT_TYPE_FOOTBALL:
	case OBJECT_TYPE_GROUND:
	case OBJECT_TYPE_PRAYER:
	case OBJECT_TYPE_SHOW_NEED:
	case OBJECT_TYPE_PFOOTBALL:
	case OBJECT_TYPE_MOBILE_STATIC:
	case OBJECT_TYPE_DUMMY:
	case OBJECT_TYPE_TOTEM_STATUE:
	case OBJECT_TYPE_BIG_FOREST:
	case OBJECT_TYPE_FISH_FARM:
	case OBJECT_TYPE_REWARD:
	case OBJECT_TYPE_SCRIPT_HIGHLIGHT:
	case OBJECT_TYPE_WATERFALL:
	case OBJECT_TYPE_HELP_ORB:
	case OBJECT_TYPE_LEASH_SELECTOR:
	case OBJECT_TYPE_ONE_OFF_SPELL:
	case OBJECT_TYPE_FURNITURE:
	case OBJECT_TYPE_FLOWERS:
	case OBJECT_TYPE_ARENA_SPELL_ICON:
	case OBJECT_TYPE_MAP_SHIELD:
		return true;
	default:
		return false;
	}
}

Object* MapCell::FindTypeOnMap(OBJECT_TYPE type, Object* object) const
{
	if (type == OBJECT_TYPE_ANY)
	{
		if (object == NULL)
		{
			return FirstObjectFixed != NULL ? FirstObjectFixed : FirstObjectMobile;
		}
		Object* next = object->GetMapChild(*this);
		if (next == NULL && DoesObjectTypeCountAsFixed(object->info->type))
		{
			return FirstObjectMobile;
		}
		return next;
	}
	Object* current;
	if (object == NULL)
	{
		current = DoesObjectTypeCountAsFixed(type) ? FirstObjectFixed : FirstObjectMobile;
	}
	else
	{
		current = object->GetMapChild(*this);
	}
	while (current != NULL)
	{
		if (current->info->type == type)
		{
			return current;
		}
		current = current->GetMapChild(*this);
	}
	return NULL;
}

Fixed* MapCell::FindFixedOnMap(Object* object)
{
	Object* current;
	if (object == NULL)
	{
		current = FirstObjectFixed;
	}
	else
	{
		current = object->GetMapChild(*this);
	}
	while (current != NULL && !current->IsFixed())
	{
		current = current->GetMapChild(*this);
	}
	return (Fixed*)current;
}

void GMap::UpdateControlMap()
{
	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		Citadel* citadel = player->citadel.Get();
		if (citadel != NULL)
		{
			citadel->UpdateInfluence(citadel->influence);
		}
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			town->UpdateInfluence(town->influence);
		}
	}
	FOREACH_LH_LIST_HEAD_SAFE(InfluenceRing, ring, GGame::g_game->GameLists.InfluenceRingList)
	{
		ring->UpdateInfluence(ring->GetInfluence());
	}
	GGame::g_game->map.Dirty = true;
	GGame::g_game->GameFlags &= ~GAME_FLAG_NEEDS_CONTROL_MAP_UPDATE;
}

void GMap::Dump() {}

void GMap::CalculateMapInfluence()
{
	InfluenceX = 0;
	for (long x = 0; x < (long)CellExtentZx[1]; x++)
	{
		CalculateMapInfluenceX();
	}
}

void GMap::CalculateMapInfluenceX()
{
	InfluenceX++;
	if (InfluenceX >= (long)CellExtentZx[0])
	{
		InfluenceX = 0;
	}
}

void MapCell::ShowMapCell(LH3DColor* colour)
{
	LH3DColor color = colour != NULL ? *colour : LH3DColor(0xff, 0xff, 0xff);
	float     z = GetZ() * MetresPerMapCell;
	LHPoint   corners[4];
	corners[0].x = GetX() * MetresPerMapCell;
	corners[0].z = z;
	corners[0].y = 0.0f;
	corners[1].x = corners[0].x + MetresPerMapCell;
	corners[1].z = z;
	corners[1].y = 0.0f;
	corners[2].x = corners[0].x + MetresPerMapCell;
	corners[2].z = z + MetresPerMapCell;
	corners[2].y = 0.0f;
	corners[3].x = corners[0].x;
	corners[3].z = z + MetresPerMapCell;
	corners[3].y = 0.0f;
	corners[0].y = LH3DIsland::GetAltitude(corners[0]) + 0.3f;
	corners[1].y = LH3DIsland::GetAltitude(corners[1]) + 0.3f;
	corners[2].y = LH3DIsland::GetAltitude(corners[2]) + 0.3f;
	corners[3].y = LH3DIsland::GetAltitude(corners[3]) + 0.3f;
	LH3DLine::AddLine(corners[0], corners[1], &color, NULL);
	LH3DLine::AddLine(corners[1], corners[2], &color, NULL);
	LH3DLine::AddLine(corners[2], corners[3], &color, NULL);
	LH3DLine::AddLine(corners[3], corners[0], &color, NULL);
}

void MapCell::SetFirstObjectMobile(Object* object)
{
	FirstObjectMobile = object;
}

void MapCell::SetFirstObjectFixed(Object* object)
{
	FirstObjectFixed = object;
}

uint32_t MapCell::GetX() const
{
	return (this - GGame::g_game->map.cells[0]) / GGame::g_game->map.CellExtentZx[0];
}

uint32_t MapCell::GetZ() const
{
	return (this - GGame::g_game->map.cells[0]) % GGame::g_game->map.CellExtentZx[0];
}

int MapCell::Collide(COLLIDE_TYPE type)
{
	return Collide() & type;
}

int MapCell::Collide(const MapCoords& coords)
{
	int result = Collide();
	if (result & COLLIDE_TYPE_FIXED)
	{
		result |= CollideWithFixe(coords);
	}
	return result;
}

uint32_t MapCell::CollideWithFixe(const MapCoords& coords)
{
	int     result = Collide();
	LHPoint point;
	point.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	point.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	point.y = coords.Altitude();
	NewCollide::Obj cell_obj(0.5f, &point);
	for (Object* object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		NewCollide* collide = object->GetCollideData();
		if (collide != NULL && collide->obj->Collide(&cell_obj))
		{
			return result | COLLIDE_TYPE_FIXED;
		}
	}
	return result;
}

bool32_t MapCell::InBounds() const
{
	uint32_t z = GetZ();
	uint32_t x = GetX();
	return x < GGame::g_game->map.CellExtentZx[1] && z < GGame::g_game->map.CellExtentZx[0];
}

long GMap::GetCollideStep()
{
	return GGlobal::Global.debug.UseBlockCollideStep ? MAP_COORDS_UNITS_PER_BLOCK : MAP_COORDS_FRACTION_MAX + 1;
}

bool32_t MapCell::IsFixed()
{
	if (FirstObjectFixed != NULL)
	{
		return FirstObjectFixed->IsFixed();
	}
	return false;
}
