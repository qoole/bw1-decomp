#include "Collide.h"

#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For LHPoint */

#include "ColourConstants.h" /* For White */
#include "Game3DObject.h"
#include "Game.h"
#include "Landscape.h"
#include "Object.h"

NewCollideDescriptor::NewCollideDescriptor(Object* obj)
{
	Game3DObject* g3d = obj->Game3dObject;
	LHMatrix&     matrix = g3d->matrix;
	LHMatrix      backup = matrix;
	float         scale = obj->GetScale();
	float         y_angle = obj->GetYAngle();
	LHPoint*      point = GLandscape::ConvertMapCoordToLandscapePoint(obj->Pos, LHPoint());
	g3d->LH3DObject::SetPosition(*point, y_angle, scale);
	Init(g3d);
	matrix = backup;
}

NewCollideDescriptor::NewCollideDescriptor(Game3DObject* obj)
{
	Init(obj);
}

NewCollideDescriptor::~NewCollideDescriptor()
{
	if (array != NULL)
	{
		LH3DMem::Free(array);
	}
	array = NULL;
}

void NewCollideDescriptor::Init(Game3DObject* obj)
{
	count = 0;
	array = NULL;

	NewCollide* collide = NEW(46) NewCollide(obj);
	LHPoint     position = collide->obj->position;

	float radius = obj->GetMesh()->BoundingBox.DiagonalLength * (obj->scale) + 1.0f;

	MinX = (int)((position.x - radius) / 10.0f);
	MaxX = (int)((position.x + radius) / 10.0f);
	MinZ = (int)((position.z - radius) / 10.0f);
	MaxZ = (int)((position.z + radius) / 10.0f);

	if (MinX < 0)
	{
		MinX = 0;
		if (MaxX < 0)
		{
			MaxX = 0;
		}
	}
	if (MinZ < 0)
	{
		MinZ = 0;
		if (MaxZ < 0)
		{
			MaxZ = 0;
		}
	}

	ArrayIndex = 0;
	CurrentX = MinX;
	CurrentZ = MinZ;

	GMap*            map = &GGame::g_game->map;
	NewCollide::Obj* cellObj = NEW(82) NewCollide::Obj(7.1f, &LHPoint(0.0f, 0.0f, 0.0f));

	array = (uint8_t*)LH3DMem::AllocClear((MaxX - MinX + 1) * (MaxZ - MinZ + 1));
	int index = 0;

	for (int x = MinX; x <= MaxX; x++)
	{
		for (int z = MinZ; z <= MaxZ; z++)
		{
			if (map->InBounds(x, z))
			{
				cellObj->position.x = (float)(x * 10 + 5);
				cellObj->position.z = (float)(z * 10 + 5);
				if (cellObj->Collide(collide->obj))
				{
					array[index] = 0xff;
					count++;
				}
			}
			index++;
		}
	}

	if (count == 0)
	{
		count = 1;
		array[(MaxX - MinX + 1) / 2 * (MaxZ - MinZ + 1) + (MaxZ - MinZ + 1) / 2] = 0xff;
	}

	delete cellObj;
	delete collide;
}

MapCell* NewCollideDescriptor::GetNext()
{
	int size = (MaxX - MinX + 1) * (MaxZ - MinZ + 1);
	for (;;)
	{
		do
		{
			do
			{
				if (ArrayIndex >= size)
				{
					return NULL;
				}
				if (array[ArrayIndex] != 0)
				{
					MapCell* cell = GGame::g_game->map.ToMap(CurrentX, CurrentZ);
					ArrayIndex++;
					CurrentZ++;
					if (CurrentZ > MaxZ)
					{
						CurrentZ = MinZ;
						CurrentX++;
						if (CurrentX > MaxX)
						{
							CurrentX = MinX;
						}
					}
					return cell;
				}
				ArrayIndex++;
				CurrentZ++;
			} while (CurrentZ <= MaxZ);
			CurrentZ = MinZ;
			CurrentX++;
		} while (CurrentX <= MaxX);
		CurrentX = MinX;
	}
}
