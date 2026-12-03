#include "LandFeature.h"

#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::g_camera */

#include <chlasm/AllMeshes.h> /* For MSH_A_WORM, MSH_Z_APPLE_BARREL, ANM_A_WORM */

#include "Game.h"
#include "Game3DObject.h"
#include "Map.h"
#include "Object.h"

static uint32_t    BigSquareState;
static int         BigSquareMinZ;
static int         BigSquareMaxZ;
static int         BigSquareMinX;
static int         BigSquareMaxX;
static LHPoint     WormAttachPoint(0.0f, 0.0f, 0.0f);
static LH3DObject* WormObject;
static LH3DObject* WormBaseObject;
static int         BigSquareCellX;
static int         BigSquareCellZ;
static int         BigSquareBlockX;
static int         BigSquareBlockZ;
static MapCell*    BigSquareCell;
static Object*     BigSquareObject;
static int         BigSquareObjectCount;
static int         BigSquareCellCount;

bool32_t ForceMinimumNearClipping;
#ifdef VERSION_BW1WCI
bool ShowInfluence = true;
#endif

void __fastcall EnumLH3DObjectOnBigSquare::Init(unsigned long x, unsigned long z)
{
	bool32_t clearEnumFlags = true;
	BigSquareBlockX = x % LAND_BLOCKS_SIDE;
	BigSquareBlockZ = z % LAND_BLOCKS_SIDE;
	BigSquareMinZ = BigSquareBlockZ * BIG_SQUARE_CELLS_PER_BLOCK - BIG_SQUARE_BORDER_CELLS;
	BigSquareMinX = BigSquareBlockX * BIG_SQUARE_CELLS_PER_BLOCK - BIG_SQUARE_BORDER_CELLS;
	BigSquareMaxZ = BigSquareMinZ + BIG_SQUARE_CELL_SPAN;
	BigSquareMaxX = BigSquareMinX + BIG_SQUARE_CELL_SPAN;
	if (BigSquareMinZ < 0)
	{
		BigSquareMinZ = 0;
	}
	if (BigSquareMinX < 0)
	{
		BigSquareMinX = 0;
	}
	if (BigSquareMaxZ > BIG_SQUARE_LAST_CELL)
	{
		BigSquareMaxZ = BIG_SQUARE_LAST_CELL;
	}
	if (BigSquareMaxX > BIG_SQUARE_LAST_CELL)
	{
		BigSquareMaxX = BIG_SQUARE_LAST_CELL;
	}
	for (;;)
	{
		BigSquareState = ENUM_BIG_SQUARE_STATE_CELL_START;
		BigSquareObjectCount = 0;
		BigSquareCellCount = 0;
		BigSquareCellX = BigSquareMinX;
		BigSquareCellZ = BigSquareMinZ;
		BigSquareObject = NULL;
		BigSquareCell = GGame::g_game->map.ToMap(BigSquareCellX, BigSquareCellZ);
		if (!clearEnumFlags)
		{
			break;
		}
		clearEnumFlags = false;
		for (LH3DObject* object = GetNext(); object != NULL; object = GetNext())
		{
			object->SetEnumFlag(false);
		}
	}
}

void EnumLH3DObjectOnBigSquare::GetNextMapCell()
{
	BigSquareCellZ++;
	if (BigSquareCellZ > BigSquareMaxZ)
	{
		BigSquareCellZ = BigSquareMinZ;
		BigSquareCellX++;
	}
	if (BigSquareCellX > BigSquareMaxX)
	{
		BigSquareCell = NULL;
		return;
	}
	BigSquareObject = NULL;
	BigSquareCell = GGame::g_game->map.ToMap(BigSquareCellX, BigSquareCellZ);
}

LH3DObject* EnumLH3DObjectOnBigSquare::GetNext()
{
	while (BigSquareState <= ENUM_BIG_SQUARE_STATE_DONE)
	{
		switch (BigSquareState)
		{
		case ENUM_BIG_SQUARE_STATE_CELL_START:
			BigSquareObject = BigSquareCell->FirstObjectFixed;
			BigSquareState = ENUM_BIG_SQUARE_STATE_FIXED_OBJECTS;
			break;
		case ENUM_BIG_SQUARE_STATE_FIXED_OBJECTS:
			if (BigSquareObject == NULL || (BigSquareObject->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
			{
				BigSquareObject = BigSquareCell->FirstObjectMobile;
				BigSquareState = ENUM_BIG_SQUARE_STATE_MOBILE_OBJECTS;
				break;
			}
			if (BigSquareObject->Game3dObject != NULL)
			{
				LH3DObject* object = BigSquareObject->Game3dObject;
				BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
				return object;
			}
			BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
			break;
		case ENUM_BIG_SQUARE_STATE_MOBILE_OBJECTS:
			if (BigSquareObject == NULL)
			{
				GetNextMapCell();
				BigSquareState = BigSquareCell != NULL ? ENUM_BIG_SQUARE_STATE_CELL_START : ENUM_BIG_SQUARE_STATE_DONE;
				break;
			}
			if (BigSquareObject->Game3dObject != NULL)
			{
				LH3DObject* object = BigSquareObject->Game3dObject;
				BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
				return object;
			}
			BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
			break;
		case ENUM_BIG_SQUARE_STATE_DONE:
			return NULL;
		}
	}
	return NULL;
}

void __fastcall LandFeature::DrawWorm(LHPoint* pos)
{
	pos->y = LH3DIsland::GetAltitude(*pos);
	if (WormObject == NULL)
	{
		WormBaseObject = LH3DObject::Create(LH3DObject::STATIC);
		WormBaseObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_Z_APPLE_BARREL), NULL, NULL);
		WormBaseObject->SetDynamicLighting(true);
		WormObject = LH3DObject::Create(LH3DObject::ANIMATED);
		WormObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_A_WORM), NULL, NULL);
		WormObject->SetDynamicLighting(true);
		WormObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_A_WORM));
		WormObject->importance = 1.0f;
	}
	WormBaseObject->SetPosition(*pos, 0.0f, 1.0f);
	WormBaseObject->GetChimneyPos(&WormAttachPoint);
	WormObject->SetPosition(WormAttachPoint, 0.0f, 1.0f);
	int       timeInc = GGame::g_game->TimeInc;
	int       cycleTime = WormObject->GetCurrentCycleTime();
	LH3DAnim* anim = WormObject->GetCurrentAnim();
	int       time = cycleTime + timeInc;
	WormObject->SetCurrentCycleTime(anim->IsCyclic() ? time % anim->Duration : min(anim->Duration - 1, time));
	LH3DIsland::GetColorAndSpecularWithFog(&WormBaseObject->matrix.GetPos(), &WormBaseObject->color,
	                                       &WormBaseObject->specular);
	WormObject->color = WormBaseObject->color;
	WormObject->specular = WormBaseObject->specular;
	WormBaseObject->AddDrawing();
	WormObject->AddDrawing();
}

float LandFeature::GetNearClipping()
{
	if (ForceMinimumNearClipping)
	{
		return 0.1f;
	}
	float height = LH3DTech::g_camera.pos.y - LH3DIsland::GetAltitude(LH3DTech::g_camera.pos);
	if (height <= 0.0f)
	{
		return 0.3f;
	}
	if (height > 20.0f)
	{
		return 3.5f;
	}
	return (height / 20.0f) * 3.2f + 0.3f;
}

void RequestChangeTexture(Object* object)
{
	if (object != NULL && object->Game3dObject != NULL)
	{
		LH3DObject* object3d = object->Game3dObject;
		LHMatrix    savedMatrix = object3d->matrix;
		float       scale = object->GetScale();
		float       yAngle = object->GetYAngle();
		{
			LHPoint position;
			GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, position);
			object3d->LH3DObject::SetPosition(position, yAngle, scale);
		}
		RequestChangeTexture(object3d);
		object3d->matrix = savedMatrix;
	}
}
