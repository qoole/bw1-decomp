#include "StreetLantern.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <chlasm/AllMeshes.h>                             /* For MSH_B_CAMPFIRE, MSH_O_TOWNLIGHT */
#include <chlasm/LHSample.h>                              /* For LH_SAMPLE_G_LANTERN_01 */
#include <Lionhead/LH3DLib/development/EclairagePublic.h> /* For struct EclairagePublic */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>      /* For LH3DIsland::GetColorAndSpecularWithFog */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>        /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SAMPLE_LOOP_FOREVER, LH_SAMPLE_PLAY_TYPE_ONCE */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                  /* For NEW */

#include "Game.h"             /* For class GGame */
#include "Game3DObject.h"     /* For class Game3DObject */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "Landscape.h"        /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "MobileStaticInfo.h" /* For class GMobileStaticInfo */
#include "Script.h"           /* For SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LANTERN */
#include "Setup.h"            /* For GSetup::WriteToFile */
#include "SoundTag.h"         /* For class SoundTag */
#include "Utils.h"            /* For GUtils::GetDistanceInMetres */

bool GStreetLantern::LanternsOn;

#ifdef VERSION_BW1WCI
GStreetLantern* GStreetLantern::Create(const MapCoords& coords, const GMobileStaticInfo* info, float scale)
#else
GStreetLantern* GStreetLantern::Create(const MapCoords& coords, const GMobileStaticInfo* info)
#endif
{
	for (Object* object = coords.FindType(OBJECT_TYPE_MOBILE_STATIC, NULL); object != NULL;
	     object = coords.FindType(OBJECT_TYPE_MOBILE_STATIC, object))
	{
		if (GUtils::GetDistanceInMetres(coords, object->Pos) < 0.5f)
		{
			return NULL;
		}
	}
	GStreetLantern* lantern = NEW(30) GStreetLantern(coords, info);
	GGame::g_game->GameLists.StreetLanterns.AddToFirst(lantern);
	if (info == &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_STREET_LANTERN])
	{
		lantern->LightType = 0;
	}
	else
	{
		lantern->LightType = 1;
	}
	lantern->CallVirtualFunctionsForCreation(coords);
	return lantern;
}

GStreetLantern::~GStreetLantern()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
	}
	Game3dObject = NULL;
	if (Light != NULL)
	{
		Light->Release();
	}
	Light = NULL;
}

void GStreetLantern::SetToZero()
{
	Sound = NULL;
	Light = NULL;
}

void GStreetLantern::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(LH3DObject::ObjectType(0));
	if (LightType != 0)
	{
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_B_CAMPFIRE), NULL, NULL);
	}
	else
	{
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_O_TOWNLIGHT), NULL, NULL);
	}
	SetPositionOnMap(Game3dObject, coords, 0.0f, 1.0f);
	InitialiseIsFixedForMapList();
	if ((Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) == 0 &&
	    (GameThing::Flags & (GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_PSYS_FLYING)) == 0)
	{
		InsertMapObject();
	}
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	Light = EclairagePublic::Create(&point, LightType);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		LHPoint offset(0.0f, GetHeight(), 0.0f);
		Sound = SoundTag::Create(this, offset, LH_SAMPLE_G_LANTERN_01, false, LH_SAMPLE_PLAY_TYPE_ONCE,
		                         LH_SAMPLE_LOOP_FOREVER, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		Sound->SetActive(LanternsOn);
	}
}

void GStreetLantern::SetAllInMap(bool32_t in_map)
{
	for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.head; lantern != NULL;
	     lantern = GGame::g_game->GameLists.StreetLanterns.GetNext(lantern))
	{
		if (in_map)
		{
			lantern->InsertMapObject();
		}
		else
		{
			lantern->RemoveMapObject();
		}
	}
}

bool GStreetLantern::InteractsWithPhysicsObjects()
{
	return false;
}

void GStreetLantern::SetLanternsOn(bool on)
{
	if (LanternsOn != on)
	{
		LanternsOn = on;
		for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.head; lantern != NULL;
		     lantern = lantern->next)
		{
			if (lantern->Sound != NULL)
			{
				lantern->Sound->SetActive(on);
			}
		}
	}
}

uint32_t GStreetLantern::IsALaternWithinDistance(MapCoords coords, float max_dist)
{
	for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.head; lantern != NULL;
	     lantern = lantern->next)
	{
		if (GUtils::GetDistanceInMetres(coords, lantern->Pos) <= max_dist)
		{
			return true;
		}
	}
	return false;
}

void GStreetLantern::Draw()
{
	Game3DObject* object = Game3dObject;
	LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
	object->AddForDrawing(this);
}

void GStreetLantern::ToBeDeleted(int delete_now)
{
	Sound = NULL;
	GGame::g_game->GameLists.StreetLanterns.Remove(this);
	Object::ToBeDeleted(delete_now);
}

uint32_t GStreetLantern::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	if (CheckAndSetSaved())
	{
		MapCoords                relative = (origin != NULL) ? (Pos - *origin) : Pos;
		const GMobileStaticInfo* lanternInfo = (const GMobileStaticInfo*)info;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LANTERN),
		        relative.ConvertToText(coordText), lanternInfo - GMobileStaticInfo::GetInfo());
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return false;
}

bool32_t GStreetLantern::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadSafe(LightType);
		file.ReadSafe((uint8_t&)LanternsOn);
		return true;
	}
	return false;
}

bool32_t GStreetLantern::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteSafe(LightType);
		file.WriteSafe((uint8_t&)LanternsOn);
		return true;
	}
	return false;
}

SCRIPT_OBJECT_TYPE GStreetLantern::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MOBILE_STATIC;
}

bool32_t GStreetLantern::CreatureMustAvoid(Creature*)
{
	return false;
}
