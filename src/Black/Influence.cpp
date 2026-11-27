#include "GameTimeConstants.h"
#include "Influence.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "CameraExclusion.h"  /* For struct CameraExclusion */
#include "Citadel.h"          /* For class Citadel */
#include "Game.h"             /* For class GGame */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "InfluenceInfo.h"    /* For class GInfluenceInfo */
#include "InterfaceStatus.h"  /* For class GInterfaceStatus */
#include "Landscape.h"        /* For class GLandscape */
#include "Player.h"           /* For class GPlayer */
#include "Script.h"           /* For enum SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"            /* For class GSetup */
#include "Town.h"             /* For class Town */
#include "Utils.h"            /* For class GUtils */
#include "VirtualInfluence.h" /* For class GVirtualInfluence */

GInfluenceInfo GInfluenceInfo::Info;

float Influence::CalculatePlayerInfluence(const MapCoords& pos, GPlayer* player, int unused, INFL_CALC_TYPE type,
                                          bool32_t include_allies)
{
	if (player == NULL)
	{
		return 0.0f;
	}
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) || player->InfiniteInfluence)
	{
		return 1.0f;
	}
	for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
	     status = player->GetNextInterfaceStatus(status))
	{
		float handInfluence = status->influence->GetInterfaceStatusInfluence(pos, type);
		if (handInfluence != 0.0f)
		{
			return handInfluence;
		}
	}
	float influence = CalculatePlayerRawInfluence(pos, player, unused);
	if (include_allies && influence <= 0.0f)
	{
		return CalculateAlliesInfluence(pos, player);
	}
	return influence;
}

float Influence::CalculatePlayerRawInfluence(const MapCoords& coords, GPlayer* player, int unused)
{
	float influence = 0.0f;
	if (player == NULL)
	{
		return 1.0f;
	}
	if (GGame::g_game->IsMultiplayerGame() && player->GetCitadel() == NULL)
	{
		return 0.0f;
	}
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) || player->InfiniteInfluence)
	{
		return 1.0f;
	}
	if (player->GetCitadel() != NULL)
	{
		influence = player->GetCitadel()->CalculateInfluence(coords, unused);
	}
	for (Town* town = NULL; (town = player->towns.GetNext(town)) != NULL;)
	{
		influence += town->CalculateInfluence(coords, unused);
	}
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (CameraExclusion::InsideInclusion(point, LHPoint(1.0f, 0.0f, 0.0f), NULL, NULL))
	{
		FOREACH_LH_LIST_HEAD_SAFE(InfluenceRing, ring, GGame::g_game->GameLists.InfluenceRingList)
		{
			GameThingWithPos* thing = ring->GetThing();
			if (thing != NULL && (thing->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
			{
				continue;
			}
			if (ring->Anti)
			{
				if (ring->GetPlayer() == player && ring->IsInInfluence(coords))
				{
					return 0.0f;
				}
			}
			else
			{
				influence += ring->CalculateInfluence(coords, player, unused);
			}
		}
		if (influence < -1.0f)
		{
			influence = -1.0f;
		}
		else if (influence > 1.0f)
		{
			influence = 1.0f;
		}
		return influence;
	}
	return 0.0f;
}

float Influence::CalculateAlliesInfluence(const MapCoords& pos, GPlayer* player)
{
	for (GPlayer* ally = player->GetNextAllyPlayer(NULL); ally != NULL; ally = player->GetNextAllyPlayer(ally))
	{
		if ((uint8_t)player->CanAllyUseInfluence(ally))
		{
			float influence = CalculatePlayerRawInfluence(pos, ally, 0);
			if (influence > 0.0f)
			{
				return influence;
			}
		}
	}
	return 0.0f;
}

bool32_t Influence::IsInPlayerRawInfluence(const MapCoords& coords, GPlayer* player)
{
	return CalculatePlayerRawInfluence(coords, player, 0) > 0.0f;
}

bool32_t Influence::IsInAntiInfluence(const MapCoords& coords, GPlayer* player)
{
	FOREACH_LH_LIST_HEAD_SAFE(InfluenceRing, ring, GGame::g_game->GameLists.InfluenceRingList)
	{
		if (ring->GetPlayer() == player && ring->Anti && ring->IsInInfluence(coords))
		{
			return true;
		}
	}
	return false;
}

float Influence::CalculateMaxEnemyInfluence(const MapCoords& pos, GPlayer* player)
{
	float maxInfluence = 0.0f;
	for (GPlayer* other = GGame::g_game->GetNextPlayer(NULL); other != NULL;
	     other = GGame::g_game->GetNextPlayer(other))
	{
		if (player != other)
		{
			float influence = CalculatePlayerInfluence(pos, other, 0, INFL_CALC_TYPE_DEFAULT, true);
			if (influence > maxInfluence)
			{
				maxInfluence = influence;
			}
		}
	}
	return maxInfluence;
}

float Influence::CalculateInfluenceOnRange(float distance, float radius, int unused)
{
	float inner = GInfluenceInfo::Info.InnerRangeScale * radius;
	if (distance <= inner)
	{
		return 1.0f;
	}
	float outer = (GInfluenceInfo::Info.FallOffRangeScale + GInfluenceInfo::Info.InnerRangeScale) * radius;
	if (distance <= outer)
	{
		return (1.0f - (distance - inner) / (outer - inner)) * (1.0f - GInfluenceInfo::Info.FallOffInfluenceLoss);
	}
	if (distance < radius)
	{
		return (1.0f - (distance - outer) / (radius - outer)) * INFLUENCE_OUTER_FALL_OFF;
	}
	return 0.0f;
}

float Influence::CalculateInfluenceAdvantage(const MapCoords& pos, GPlayer* player)
{
	float influence = CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, true);
	return influence - CalculateMaxEnemyInfluence(pos, player);
}

GPlayer* Influence::CalculateMostInfluentialPlayer(const MapCoords& pos, float* influence)
{
	float    maxInfluence = 0.0f;
	GPlayer* mostInfluential = GGame::g_game->GetNeutralPlayer();
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		float playerInfluence = CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, true);
		if (playerInfluence > maxInfluence)
		{
			maxInfluence = playerInfluence;
			mostInfluential = player;
		}
	}
	if (influence != NULL)
	{
		*influence = maxInfluence;
	}
	return mostInfluential;
}

void Influence::FindPosOutsidePlayerInfluence(MapCoords& result, const MapCoords& start, GPlayer* player)
{
	MapCoords pos = start;
	int       attempts = INFLUENCE_FIND_POS_MAX_ATTEMPTS;
	long      x = 1;
	long      z = 1;
	bool      found = false;
	while (!found)
	{
		if (CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f)
		{
			attempts--;
			pos += *GUtils::Spiral(x, z);
			if (attempts == 0)
			{
				return;
			}
		}
		else
		{
			found = true;
		}
	}
	result = pos;
}

InfluenceRing::InfluenceRing(const MapCoords& coords, GPlayer* player, float radius, int anti)
{
	SetThing(NULL);
	Pos = coords;
	this->player.Set(player);
	Influence = radius;
	GGame::g_game->GameLists.InfluenceRingList.AddToFirst(this);
	Anti = anti;
}

InfluenceRing::InfluenceRing(GameThingWithPos* thing, GPlayer* player, float radius, int anti)
{
	SetThing(thing);
	Pos = thing->Pos;
	this->player.Set(player);
	Influence = radius;
	GGame::g_game->GameLists.InfluenceRingList.AddToFirst(this);
	Anti = anti;
}

void InfluenceRing::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.InfluenceRingList.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

float InfluenceRing::CalculateInfluence(const MapCoords& coords, GPlayer* player, int unused)
{
	if (player != GetPlayer())
	{
		return 0.0f;
	}
	if (Anti)
	{
		return 0.0f;
	}
	float distance = GUtils::GetDistanceInMetres(Pos, coords);
	return ::Influence::CalculateInfluenceOnRange(distance, Influence, unused);
}

void InfluenceRing::SetThing(GameThingWithPos* thing)
{
	if (thing != NULL)
	{
		info.Set(thing);
	}
	else
	{
		info.Clear();
	}
}

void InfluenceRing::DebugDraw() {}

InfluenceRing* InfluenceRing::Create(GameThingWithPos* thing, GPlayer* player, float radius, int anti)
{
	return NEW(400) InfluenceRing(thing, player, radius, anti);
}

InfluenceRing* InfluenceRing::Create(const MapCoords& coords, GPlayer* player, float radius, int anti)
{
	return NEW(410) InfluenceRing(coords, player, radius, anti);
}

void InfluenceRing::DeleteRingsAt(const MapCoords& coords)
{
	for (InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.GetNext(NULL); ring != NULL;)
	{
		InfluenceRing* next = GGame::g_game->GameLists.InfluenceRingList.GetNext(ring);
		if (ring->IsInInfluence(coords))
		{
			ring->ToBeDeleted(0);
		}
		ring = next;
	}
}

bool32_t InfluenceRing::IsInInfluence(const MapCoords& coords) const
{
	float distance = GUtils::GetDistanceInMetres(Pos, coords);
	return distance <= GetInfluence();
}

uint32_t InfluenceRing::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	MapCoords relative = (&coords != NULL) ? (Pos - coords) : Pos;
	if (info.IsClear())
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_INFLUENCE_RING),
		        Pos.ConvertToText(coordText), GetPlayer()->GetPlayerNumber(), (double)Influence);
		GSetup::WriteToFile(this, file, text, strlen(text));
		return true;
	}
	return false;
}

void InfluenceRing::UpdateInfluence(float influence)
{
	Influence = influence;
}

bool32_t InfluenceRing::CheckThing()
{
	if (!info.IsClear() && !info.IsValid())
	{
		ToBeDeleted(0);
		return false;
	}
	return true;
}

void InfluenceRing::ProcessRings()
{
	for (InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.GetNext(NULL); ring != NULL;)
	{
		InfluenceRing* next = GGame::g_game->GameLists.InfluenceRingList.GetNext(ring);
		ring->Process();
		ring = next;
	}
}

GameThingWithPos* InfluenceRing::GetThing()
{
	if (!info.IsClear() && info.IsValid())
	{
		return (GameThingWithPos*)info.GetBase();
	}
	return NULL;
}

void InfluenceRing::Process()
{
	if (!info.IsClear())
	{
		if (info.IsValid())
		{
			Pos = ((GameThingWithPos*)info.GetBase())->Pos;
		}
		else
		{
			ToBeDeleted(0);
		}
	}
}

SCRIPT_OBJECT_TYPE InfluenceRing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_INFLUENCE_RING;
}

bool32_t InfluenceRing::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr(dynamic_cast<GameThingWithPos*>(info.GetBase()));
		file.WritePtr(player.Get());
		file.WriteIt(Influence);
		file.WriteIt(Anti);
		return true;
	}
	return false;
}

bool32_t InfluenceRing::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		GameThing* thing;
		file.ReadPtr(&thing);
		info.Set(thing);
		file.ReadPtr((GameThing**)&player);
		file.ReadIt(Influence);
		file.ReadIt(Anti);
		return true;
	}
	return false;
}
