#include "StreetLight.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For class LH3DMesh */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "Game.h"         /* For class GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "Object.h"       /* For class Object */
#include "Script.h"       /* For SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LIGHT */
#include "Setup.h"        /* For GSetup::WriteToFile */
#include "Utils.h"        /* For GUtils::GetDistanceInMetres */

GStreetLight::GStreetLight(const MapCoords& coords) : GameThingWithPos(coords)
{
	GGame::g_game->GameLists.StreetLights.AddToFirst(this);
}

void GStreetLight::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.StreetLights.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

GStreetLight* GStreetLight::Create(const MapCoords& coords)
{
	GStreetLight* streetLight = NEW(31) GStreetLight(coords);
	if (streetLight)
	{
		streetLight->CallVirtualFunctionsForCreation(coords);
	}
	return streetLight;
}

void GStreetLight::CallVirtualFunctionsForCreation(const MapCoords& coords) {}

uint32_t GStreetLight::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (&coords != NULL) ? (Pos - coords) : Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LIGHT),
		        relative.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

void GStreetLight::SaveAllStreetLights(LHOSFile& file, const MapCoords& coords)
{
	for (GStreetLight* streetLight = GGame::g_game->GameLists.StreetLights.head; streetLight != NULL;
	     streetLight = GGame::g_game->GameLists.StreetLights.GetNext(streetLight))
	{
		streetLight->SaveObject(file, coords);
	}
}

void GStreetLight::DeleteAllTouching(const MapCoords& coords)
{
	GStreetLight* next;
	for (GStreetLight* streetLight = GGame::g_game->GameLists.StreetLights.head; streetLight != NULL;
	     streetLight = next)
	{
		next = GGame::g_game->GameLists.StreetLights.GetNext(streetLight);
		if (streetLight->IsTouching(coords))
		{
			streetLight->ToBeDeleted(0);
		}
	}
}

bool32_t GStreetLight::IsTouching(Object* target, float epsilon)
{
	if (GetDistanceFromObject(target) <= epsilon)
	{
		return true;
	}
	return false;
}

bool32_t GStreetLight::IsTouching(const MapCoords& coords)
{
	if (GetDistanceFromObject(coords) <= 0.0f)
	{
		return true;
	}
	return false;
}

float GStreetLight::Get2DRadius() const
{
	return 20.0f;
}

float GStreetLight::GetDistanceFromObject(Object* other)
{
	float         distance = GUtils::GetDistanceInMetres(Pos, other->Pos);
	Game3DObject* object3d = other->Game3dObject;
	float         objectScale = other->GetScale();
	float otherRadius = max(object3d->GetMesh()->GetBoundingBox().size.x, object3d->GetMesh()->GetBoundingBox().size.z);
	return distance - (Get2DRadius() + otherRadius * objectScale);
}

float GStreetLight::GetDistanceFromObject(const MapCoords& coords)
{
	return GUtils::GetDistanceInMetres(Pos, coords) - Get2DRadius();
}

bool32_t GStreetLight::Save(GameOSFile& file)
{
	return GameThingWithPos::Save(file) != false;
}

bool32_t GStreetLight::Load(GameOSFile& file)
{
	return GameThingWithPos::Load(file) != false;
}

void GStreetLight::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
}
