#include "GameArea.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */

#include "Game.h"
#include "Script.h" /* For enum SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"
#include "Utils.h"

#define GAME_AREA_DELETE_DISTANCE 50.0f
#define GAME_AREA_DRAW_HEIGHT     0.5f

static bool32_t  NewAreaStarted;
static MapCoords NewAreaPos;

GameArea::GameArea(const MapCoords& coords, float radius)
{
	Pos = coords;
	Radius = radius;
	GGame::g_game->map.GameAreas.AddToFirst(this);
}

GameArea::~GameArea()
{
	GGame::g_game->map.GameAreas.Remove(this);
}

void GameArea::Draw()
{
	GUtils::Circle::DrawCircleOnMap(Pos, Radius, LH3DColor(0xcd, 0x00, 0xcd, 0xff), GAME_AREA_DRAW_HEIGHT, true);
}

uint32_t GameArea::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	MapCoords relative = (&coords != NULL) ? (Pos - coords) : Pos;
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_AREA), relative.ConvertToText(coordText),
	        Radius);
	GSetup::WriteToFile(this, file, text, strlen(text));
	return true;
}

float GameArea::GetDistanceFromEdge(const MapCoords& pos)
{
	float     angle = GUtils::Get3DAngleFromXZ(pos, Pos);
	MapCoords edge = Pos + GUtils::GetPosFromAngle(angle, Radius);
	return GUtils::GetDistanceInMetres(edge, pos);
}

void GameArea::DrawAll()
{
	GameArea* area = NULL;
	while ((area = GGame::g_game->map.GameAreas.GetNext(area)) != NULL)
	{
		area->Draw();
	}
}

void GameArea::SaveAll(LHOSFile& file, const MapCoords& coords)
{
	GameArea* area = NULL;
	while ((area = GGame::g_game->map.GameAreas.GetNext(area)) != NULL)
	{
		area->SaveObject(file, coords);
	}
}

void GameArea::DeleteNearest(const MapCoords& pos)
{
	GameArea* area = NULL;
	GameArea* nearest = NULL;
	float     nearestDistance = GAME_AREA_DELETE_DISTANCE;
	while ((area = GGame::g_game->map.GameAreas.GetNext(area)) != NULL)
	{
		float distance = area->GetDistanceFromEdge(pos);
		if (distance < nearestDistance)
		{
			nearestDistance = distance;
			nearest = area;
		}
	}
	if (NewAreaStarted && GUtils::GetDistanceInMetres(NewAreaPos, pos) < nearestDistance)
	{
		NewAreaStarted = false;
		return;
	}
	if (nearest != NULL)
	{
		delete nearest;
	}
}

void GameArea::Process() {}

MapCoords* GameArea::GetPos()
{
	return &Pos;
}

float GameArea::GetRadius()
{
	return Radius;
}
