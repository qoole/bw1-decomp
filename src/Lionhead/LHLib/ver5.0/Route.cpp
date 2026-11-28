#include <Lionhead/LHLib/ver5.0/RPHolder.h>

#include <Black/LandscapeConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include <Lionhead/LHLib/ver5.0/RPFollow.h>

#include <stddef.h> /* For NULL */

const float SquareSize = 80.0f;

RPHolder::RPHolder()
{
	Follow = NULL;
	Empty();
}

void RPHolder::InitialiseSystem(void(__cdecl* search_square)(int, int, RPHolder*),
                                void(__cdecl* add_special_objects)(RPHolder*))
{
	SearchSquare = search_square;
	AddSpecialObjects = add_special_objects;
}

void RPHolder::Init(RPFollow* follow)
{
	Follow = follow;
}

void RPHolder::Empty()
{
	int i;
	IgnoredStart = NULL;
	IgnoredDest = NULL;
	field_0x5001c = false;
	AvoidCount = 0;
	ObjectMargin = 0.0f;
	SquareLinkCount = 0;
	for (i = 0; i < 0x1000; i++)
	{
		SquareLists[i].y = 0xffff;
		SquareLists[i].x = 0;
	}
}

void RPHolder::SearchRPSquare(int x, int z)
{
	int i;
	int j;
	SquareLists[z * 64 + x].x = 1;
	for (j = 0; j < 8; j++)
	{
		for (i = 0; i < 8; i++)
		{
			SearchSquare(i + x * 8, j + z * 8, this);
		}
	}
}

bool32_t RPHolder::SquareDoesNotContain(int object_id, int x, int z)
{
	vec2u16* square = &SquareLists[(z >> 3) * 64 + (x >> 3)];
	if (square->y == 0xffff)
	{
		return true;
	}
	RPLink* link = &SquareLinks[(short)square->y];
	while (link != NULL)
	{
		if (AvoidArray[(short)link->x].ObjectId == object_id)
		{
			return false;
		}
		if (link->y == 0xffff)
		{
			break;
		}
		link = &SquareLinks[(short)link->y];
	}
	return true;
}

void RPLink::Set(short x, short y)
{
	this->x = x;
	this->y = y;
}

void RPHolder::RegisterOnMapSquares(RPAvoid* avoid, int index)
{
	int x;
	int z;
	int min_x = (int)((avoid->Centre.x - avoid->Radius) / SquareSize);
	int max_x = (int)((avoid->Radius + avoid->Centre.x) / SquareSize);
	int min_z = (int)((avoid->Centre.y - avoid->Radius) / SquareSize);
	int max_z = (int)((avoid->Centre.y + avoid->Radius) / SquareSize);
	for (z = min_z; z <= max_z; z++)
	{
		for (x = min_x; x <= max_x; x++)
		{
			vec2u16* square = &SquareLists[z * 64 + x];
			short    first_link = square->y;
			square->y = SquareLinkCount;
			if (SquareLinkCount < 0x4000)
			{
				SquareLinks[SquareLinkCount++].Set(index, first_link);
			}
		}
	}
}

bool32_t RPHolder::GetSidePointOfStartObject(int avoid, const Point2D& from, Point2D& side_point, int side)
{
	RPAvoid* object = &AvoidArray[avoid];
	Point2D  diff = object->Centre - from;
	float    dist_sq = diff.GetSizeSq();
	if (dist_sq < 0.0001f)
	{
		side_point.x = object->Centre.x;
		side_point.y = object->Radius + object->Centre.y;
		return false;
	}
	float radius = object->Radius;
	float radius_sq = radius * radius;
	if (radius_sq + 0.001f > dist_sq)
	{
		Point2D inside;
		inside.x = from.x - object->Centre.x;
		inside.y = from.y - object->Centre.y;
		inside.SetSize(radius);
		side_point.x = inside.x + object->Centre.x;
		side_point.y = inside.y + object->Centre.y;
		return false;
	}
	float ratio = radius_sq / (dist_sq - radius_sq);
	if (ratio <= 0.0f)
	{
		ratio = 0.0f;
	}
	float cos_angle = 1.0f / (ratio + 1.0f);
	float sin_angle = (float)sqrt(ratio) * cos_angle;
	if (side == 2)
	{
		side_point.x = cos_angle * diff.x + from.x - sin_angle * diff.y;
		side_point.y = sin_angle * diff.x + cos_angle * diff.y + from.y;
	}
	else
	{
		side_point.x = sin_angle * diff.y + cos_angle * diff.x + from.x;
		side_point.y = from.y - sin_angle * diff.x + cos_angle * diff.y;
	}
	return true;
}
