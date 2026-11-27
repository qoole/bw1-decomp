#include "ShowNeeds.h"

#include <math.h> /* For atan2f */

#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For LH3DAnim::GetPackedAnim */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetColorAndSpecularWithFog */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Camera.h"           /* For class GCamera */
#include "Game.h"             /* For class GGame */
#include "Game3DObject.h"     /* For class Game3DObject */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "GameThingWithPos.h" /* For class GameThingWithPos */
#include "Landscape.h"        /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "ShowNeedsInfo.h"    /* For class GShowNeedsInfo */
#include "ShowNeedsVisuals.h" /* For class ShowNeedsVisuals */
#include "WorshipSite.h"      /* For class WorshipSite */
#include "WorshipTotem.h"     /* For class WorshipTotem */

#define SHOW_NEEDS_VISUALS_SNOW_LEVEL       45
#define SHOW_NEEDS_VISUALS_ZOOM_TIME        1.0f
#define SHOW_NEEDS_VISUALS_SHRINK_DIVISOR   5.0f
#define SHOW_NEEDS_VISUALS_TICKS_PER_SECOND 1000.0f

GShowNeedsInfo GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_LAST];

ShowNeeds::ShowNeeds(GameThingWithPos* game_thing)
{
	thing.Set(game_thing);
	for (uint32_t i = 0; i < SHOW_NEEDS_NUM_VISUALS; i++)
	{
		visuals[i] = NEW(23) ShowNeedsVisuals(game_thing->Pos, this, &GShowNeedsInfo::Infos[i]);
		if (visuals[i] == NULL)
		{
			break;
		}
	}
}

void ShowNeeds::ToBeDeleted(int delete_now)
{
	for (int i = 0; i < SHOW_NEEDS_NUM_VISUALS; i++)
	{
		if (visuals[i] != NULL)
		{
			visuals[i]->ToBeDeleted(delete_now);
		}
	}
	GameThing::ToBeDeleted(delete_now);
}

ShowNeeds* ShowNeeds::Create(GameThingWithPos* game_thing)
{
	ShowNeeds* needs = NEW(49) ShowNeeds(game_thing);
	if (needs != NULL)
	{
		return needs;
	}
	return NULL;
}

uint32_t ShowNeeds::Process()
{
	if (thing.Get() != NULL && thing.Get()->IsAvailable() == true)
	{
		for (uint32_t i = 0; i < SHOW_NEEDS_NUM_VISUALS; i++)
		{
			float need;
			switch (i)
			{
			case SHOW_NEEDS_INFO_HUNGER:
				need = thing.Get()->CalculateDesireForFood();
				break;
			case SHOW_NEEDS_INFO_LIFE:
				need = thing.Get()->CalculateDesireForRest();
				break;
			case SHOW_NEEDS_INFO_HIDING:
				need = thing.Get()->CalculatePeopleHidingIndicator();
				break;
			}
			visuals[i]->Process(need);
		}
		return 1;
	}
	ToBeDeleted(false);
	return 3;
}

void ShowNeeds::Draw()
{
	for (uint32_t i = 0; i < SHOW_NEEDS_NUM_VISUALS; i++)
	{
		visuals[i]->Draw(i);
	}
}

GPlayer* ShowNeeds::GetPlayer()
{
	if (thing.Get() != NULL)
	{
		return thing.Get()->GetPlayer();
	}
	return NULL;
}

LHPoint ShowNeeds::GetLandscapePoint()
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(thing.Get()->Pos, point);
	point.y += thing.Get()->GetHeight();
	return point;
}

bool32_t ShowNeeds::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(thing.Get());
		file.WritePtrArray((GameThing**)visuals, SHOW_NEEDS_NUM_VISUALS);
		return true;
	}
	return false;
}

bool32_t ShowNeeds::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&thing);
		file.ReadPtrArray((GameThing**)visuals);
		return true;
	}
	return false;
}

uint32_t ShowNeeds::GetShowNeedsPos(uint32_t need, MapCoords* pos)
{
	((WorshipTotem*)thing.Get())->Site->GetShowNeedsPos(need, pos);
	return 1;
}

ShowNeedsVisuals::ShowNeedsVisuals(const MapCoords& coords, GameThing* game_thing, const GShowNeedsInfo* info)
	: Object(coords, info)
{
	Need = 0.0f;
	this->game_thing.Set(game_thing);
	ScaleZoomer.SetPosition(0.0f);
	CallVirtualFunctionsForCreation(Pos);
}

void ShowNeedsVisuals::ToBeDeleted(int delete_now)
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

void ShowNeedsVisuals::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(Get3DType(GetMesh()));
	if (Game3dObject != NULL)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
		field_0x54 = 0;
		SetScale(1.0f);
	}
}

uint32_t ShowNeedsVisuals::Process(float need)
{
	Need = need;
	return 1;
}

void ShowNeedsVisuals::Draw(unsigned long need)
{
	if (Game3dObject != NULL)
	{
		Game3dObject->SnowLevelScale = SHOW_NEEDS_VISUALS_SNOW_LEVEL;
		Game3dObject->MaxSnowLevel = SHOW_NEEDS_VISUALS_SNOW_LEVEL;
	}
	if (Need > GetInfo()->MinNeed)
	{
		if (Game3dObject != NULL)
		{
			ScaleZoomer.SetDestination(GetNeedPercentage(), SHOW_NEEDS_VISUALS_ZOOM_TIME);
			ScaleZoomer.Update(LH3DTech::GetGameTimeInc() / SHOW_NEEDS_VISUALS_TICKS_PER_SECOND);
			float     current = ScaleZoomer.GetCurrentValue();
			float     height = current * GetInfo()->Height;
			MapCoords coords;
			game_thing.Get()->GetShowNeedsPos(need, &coords);
			coords.altitude = height;
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
			LHPoint toCamera;
			GGame::g_game->GetCamera()->GetPosition(toCamera);
			toCamera.x -= point.x;
			toCamera.z -= point.z;
			SetPositionOnMap(Game3dObject, coords, atan2f(toCamera.z, toCamera.x) + HALF_PI_F, 1.0f);
			float shrinkBelow = (GetInfo()->MaxNeed - GetInfo()->MinNeed) / SHOW_NEEDS_VISUALS_SHRINK_DIVISOR;
			if (current < shrinkBelow)
			{
				float    scale = (current - GetInfo()->MinNeed) / (shrinkBelow - GetInfo()->MinNeed);
				LHMatrix matrix = Game3dObject->matrix;
				Game3dObject->matrix.ScaleMatrixOnly(scale);
				Game3DObject* object = Game3dObject;
				LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
				object->AddForDrawing(this);
				Game3dObject->matrix = matrix;
			}
			else
			{
				Game3DObject* object = Game3dObject;
				LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
				object->AddForDrawing(this);
			}
		}
	}
	else
	{
		ScaleZoomer.SetPosition(Need);
	}
}

GPlayer* ShowNeedsVisuals::GetPlayer()
{
	return game_thing.Get()->GetPlayer();
}

void ShowNeedsVisuals::StartAnim()
{
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(GetInfo()->Anim));
	Game3dObject->SetCurrentCycleTime(0);
}

float ShowNeedsVisuals::GetNeedPercentage()
{
	return min(Need, GetInfo()->MaxNeed) / GetInfo()->MaxNeed;
}

bool32_t ShowNeedsVisuals::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(field_0x54);
		file.WriteIt(Scale);
		file.WritePtr(game_thing.Get());
		file.WriteIt(Need);
		return true;
	}
	return false;
}

bool32_t ShowNeedsVisuals::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(field_0x54);
		file.ReadIt(Scale);
		file.ReadPtr((GameThing**)&game_thing);
		file.ReadIt(Need);
		return true;
	}
	return false;
}

void ShowNeedsVisuals::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
}
