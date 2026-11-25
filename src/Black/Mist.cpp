#include "Mist.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DMist.h>   /* For class LH3DMist */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"
#include "MapCoords.h"
#include "Object.h"
#include "Setup.h"
#include "Utils.h"

Mist::Mist(const MapCoords& coords, float scale, unsigned long colour, float height_scale) : GameThingWithPos(coords)
{
	Colour = colour;
	Scale = scale;
	HeightScale = height_scale;
	GGame::g_game->GameLists.mist.AddToFirst(this);
	MistObject = NULL;
	Fading = false;
}

void Mist::ToBeDeleted(bool32_t delete_now)
{
	if (MistObject.Get() != NULL)
	{
		MistObject->Release();
		MistObject = NULL;
	}
	GGame::g_game->GameLists.mist.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

Mist* Mist::Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
                   float height_scale)
{
	return Create(coords, scale, (((((alpha << 8) + red) << 8) + green) << 8) + blue, height_scale);
}

Mist* Mist::Create(const MapCoords& coords, float scale, unsigned long colour, float height_scale)
{
	Mist* mist = NEW(48) Mist(coords, scale, colour, height_scale);
	if (mist != NULL)
	{
		mist->CallVirtualFunctionsForCreation(coords);
	}
	return mist;
}

void Mist::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		MistObject = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		if (MistObject.Get() != NULL)
		{
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
			MistObject->SetPosition(point, 0.0f, 1.0f);
			MistObject->Scale = Scale;
			MistObject->SetColorSpecular(Colour, 0);
			MistObject->Flags |= LH3D_MIST_FLAG_USE_ALPHA;
			MistObject->Alpha = Colour >> 24;
			if (HeightScale != 1.0f)
			{
				MistObject->Ratio = HeightScale;
				MistObject->Flags |= LH3D_MIST_FLAG_USE_RATIO;
			}
		}
	}
}

uint32_t Mist::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char coordText[100];
	char text[200];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (&coords != NULL) ? (Pos - coords) : Pos;
		float     altitude = Pos.altitude;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MIST), relative.ConvertToText(coordText),
		        (double)altitude, Colour, (double)Scale, (double)HeightScale);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

void Mist::SaveAllMists(LHOSFile& file, const MapCoords& coords)
{
	for (Mist* mist = GGame::g_game->GameLists.mist.head; mist != NULL;
	     mist = GGame::g_game->GameLists.mist.GetNext(mist))
	{
		mist->SaveObject(file, coords);
	}
}

void Mist::DeleteAllMistsAt(const MapCoords& coords)
{
	Mist* next;
	for (Mist* mist = GGame::g_game->GameLists.mist.head; mist != NULL; mist = next)
	{
		next = GGame::g_game->GameLists.mist.GetNext(mist);
		if (mist->IsPosInside(coords))
		{
			mist->ToBeDeleted(false);
		}
	}
}

float Mist::Get2DRadius() const
{
	return max(MistObject->GetMesh()->GetBoundingBox().size.x, MistObject->GetMesh()->GetBoundingBox().size.z) * Scale;
}

float Mist::GetMistHeight()
{
	return MistObject->GetMesh()->GetBoundingBox().size.y * Scale * 2.0f;
}

bool32_t Mist::IsObjectWithinDistance(Object* object, float distance)
{
	return GetDistanceFromObject(object) <= distance;
}

bool32_t Mist::IsPosInside(const MapCoords& coords)
{
	return GetDistanceFromObject(coords) <= 0.0f;
}

float Mist::GetDistanceFromObject(Object* object)
{
	float         distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
	Game3DObject* object3d = object->Game3dObject;
	float         scale = object->GetScale();
	float radius = max(object3d->GetMesh()->GetBoundingBox().size.x, object3d->GetMesh()->GetBoundingBox().size.z);
	return distance - (Get2DRadius() + radius * scale);
}

float Mist::GetDistanceFromObject(const MapCoords& coords)
{
	return GUtils::GetDistanceInMetres(Pos, coords) - Get2DRadius();
}

void Mist::SetFade(float start_scale, float end_scale, float start_alpha, float end_alpha, float duration)
{
	FadeDuration = duration * MIST_FADE_TURNS_PER_SECOND;
	Fading = true;
	FadeTime = 0.0f;
	Scale = start_scale;
	MistObject->Scale = Scale;
	ScaleStep = (end_scale - Scale) / FadeDuration;
	MistObject->Alpha = (long)start_alpha;
	AlphaStep = (end_alpha - start_alpha) / FadeDuration;
	Alpha = start_alpha;
}

float Mist::GetFadePercentage()
{
	return FadeTime / FadeDuration;
}

void Mist::Process()
{
	if (Fading)
	{
		float fadeTime = FadeTime + 1.0f;
		if (fadeTime > FadeDuration)
		{
			Fading = false;
		}
		else
		{
			FadeTime = fadeTime;
			Scale += ScaleStep;
			MistObject->Scale = Scale;
			Alpha += AlphaStep;
			if (Alpha < 0.0f)
			{
				Alpha = 0.0f;
			}
			if (Alpha > MIST_OPACITY_RANGE)
			{
				Alpha = MIST_OPACITY_RANGE;
			}
			MistObject->Alpha = (long)Alpha;
		}
	}
}

SCRIPT_OBJECT_TYPE Mist::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MIST;
}

bool32_t Mist::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Scale);
		file.WriteIt(Colour);
		file.WriteIt(HeightScale);
		return true;
	}
	return false;
}

bool32_t Mist::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(Scale);
		file.ReadIt(Colour);
		file.ReadIt(HeightScale);
		return true;
	}
	return false;
}

void Mist::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
}
