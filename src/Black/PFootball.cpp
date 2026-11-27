#include "PFootball.h"
#include "FootballPositionInfo.h"
#include "FootballInfo.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "Game3DObject.h"
#include "Landscape.h"
#include "MapCoordsMeters.h"
#include "GameTimeConstants.h" /* For SecondsPerYear, after MetresPerMapCell in .rdata */
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

GPFootballInfo         GPFootballInfo::Infos[FOOTBALL_INFO_LAST];
GPFootballPositionInfo GPFootballPositionInfo::Infos[PFOOTBALL_POSITION_INFO_LAST];
LH3DMesh*              PFootball::Mesh = NULL;

PPlannedFootball::PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town_, float y_angle,
                                   float scale, float food)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	town.Set(town_);
	if (town.Get() != NULL)
	{
		town->AddPlanned(this);
	}
}

void PPlannedFootball::ToBeDeleted(int delete_now)
{
	if (town.Get() != NULL)
	{
		town->RemovePlanned(this);
	}
	PlannedMultiMapFixed::ToBeDeleted(delete_now);
}

GPFootballInfo* PPlannedFootball::GetInfo()
{
	return (GPFootballInfo*)info.Get();
}

MultiMapFixed* PPlannedFootball::CreatePlanned(float food)
{
	float      yAngle = YAngle;
	Town*      owner = town.Get();
	PFootball* football = PFootball::Create(Pos, GetInfo(), owner, yAngle, GetScale(), food);
	if (football != NULL)
	{
		PostCreatePlanned(*football);
		ToBeDeleted(0);
		return football;
	}
	return NULL;
}

PFootball::PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town_, float y_angle, float scale,
                     float food)
	: MultiMapFixed(coords, info, y_angle, scale, food, 1)
{
	town = town_;
	if (town_ != NULL)
	{
		town->AddStructureToTown(this);
		PlayState = PFOOTBALL_STATE_WAITING_FOR_PLAYERS;
	}
	if (Mesh == NULL)
	{
		uint32_t length;
		LHFileLength(".\\data\\football.l3d", &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(".\\data\\football.l3d", data, length, NULL);
		Mesh = LH3DMesh::Create(data, false);
		LH3DMem::Free(data);
	}
}

PFootball::~PFootball()
{
	if (town.Get() != NULL)
	{
		town->RemoveStructureFromTown(this);
		PlayState = PFOOTBALL_STATE_NONE;
	}
}

PFootball* PFootball::Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
                             float scale, float food)
{
	PFootball* football = NEW(111) PFootball(coords, info, town, y_angle, scale, food);
	if (football != NULL)
	{
		football->SetScale(1.0f);
		football->CallVirtualFunctionsForCreation(coords);
	}
	return football;
}

PlannedMultiMapFixed* PFootball::ConvertToPlanned()
{
	PPlannedFootball* planned =
		NEW(126) PPlannedFootball(Pos, (const GPFootballInfo*)GetInfo(), town.Get(), GetYAngle(), GetScale(), -1.0f);
	if (planned != NULL)
	{
		ToBeDeleted(0);
	}
	return planned;
}

int PFootball::AddPlayer(Villager* villager)
{
	for (uint32_t i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		if (Players[i].Get() == villager)
		{
			return i;
		}
		if (Players[i].Get() == NULL)
		{
			Players[i] = villager;
			return i;
		}
	}
	PlayState = PFOOTBALL_STATE_FULL;
	return -1;
}

int PFootball::GetPlayerIndex(Villager* villager)
{
	for (uint32_t i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		if (Players[i].Get() == villager)
		{
			return i;
		}
	}
	return -1;
}

MapCoords PFootball::GetPlayerPosition(Villager* villager)
{
	for (uint32_t i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		if (Players[i].Get() == villager)
		{
			MapCoords offset;
			offset.SetMetersX(GPFootballPositionInfo::Infos[i].X);
			offset.SetMetersZ(GPFootballPositionInfo::Infos[i].Z);
			offset.SetAltitude(0.0f);
			return Pos + offset;
		}
	}
	return MapCoords((unsigned short)0, (unsigned short)0);
}

MapCoords PFootball::GetRandomEdgePosition()
{
	float random = GAME_FLOAT_RAND(209, TWO_PI);
	float angle = random;
	return GetNearestEdge(angle, 0.0f);
}

bool32_t PFootball::IsSettingUpDone()
{
	if (PlayState == PFOOTBALL_STATE_FULL && SettingUpState == PFOOTBALL_SETTING_UP_STATE_DONE)
	{
		return true;
	}
	return false;
}

bool32_t PFootball::GetOpposingGoalDistanceAndAngle(Villager* villager, int* distance, long* angle)
{
	int side = GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Side;
	for (uint32_t i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		if (Players[i].Get() != villager)
		{
			int index = GetPlayerIndex(Players[i].Get());
			if ((index == PFOOTBALL_POSITION_INFO_GOAL_1 || index == PFOOTBALL_POSITION_INFO_GOAL_2) &&
			    side != GPFootballPositionInfo::Infos[index].Side)
			{
				MapCoords goal((unsigned short)GPFootballPositionInfo::Infos[index].X,
				               (unsigned short)GPFootballPositionInfo::Infos[index].Z);
				goal += Pos;
				*distance = GUtils::FastDistance(villager->Pos, goal);
				*angle = GUtils::GetAngleFromXZ(villager->Pos, goal) & GAME_ANGLE_MASK;
				return true;
			}
		}
	}
	return false;
}

Villager* PFootball::GetNearestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* result;
	uint32_t  best = 0xffffffff;
	for (int i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player)
		{
			if (GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Side !=
			    GPFootballPositionInfo::Infos[GetPlayerIndex(player)].Side)
			{
				uint32_t dist = GUtils::FastDistance(villager->Pos, Players[i].Get()->Pos);
				if (dist < best)
				{
					best = dist;
					result = player;
				}
			}
		}
	}
	*distance = best;
	return result;
}

Villager* PFootball::GetNearestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* result;
	uint32_t  best = 0xffffffff;
	for (int i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player)
		{
			if (GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Side ==
			    GPFootballPositionInfo::Infos[GetPlayerIndex(player)].Side)
			{
				uint32_t dist = GUtils::FastDistance(villager->Pos, Players[i].Get()->Pos);
				if (dist < best)
				{
					best = dist;
					result = player;
				}
			}
		}
	}
	*distance = best;
	return result;
}

Villager* PFootball::GetFurthestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* result;
	uint32_t  best = 0;
	for (int i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player)
		{
			if (GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Side !=
			    GPFootballPositionInfo::Infos[GetPlayerIndex(player)].Side)
			{
				uint32_t dist = GUtils::FastDistance(villager->Pos, Players[i].Get()->Pos);
				if (dist > best)
				{
					best = dist;
					result = player;
				}
			}
		}
	}
	*distance = best;
	return result;
}

Villager* PFootball::GetFurthestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* result;
	uint32_t  best = 0;
	for (int i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player)
		{
			if (GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Side ==
			    GPFootballPositionInfo::Infos[GetPlayerIndex(player)].Side)
			{
				uint32_t dist = GUtils::FastDistance(villager->Pos, Players[i].Get()->Pos);
				if (dist > best)
				{
					best = dist;
					result = player;
				}
			}
		}
	}
	*distance = best;
	return result;
}

void PFootball::Draw()
{
	MultiMapFixed::Draw();
}

void PFootball::StartSettingUp(Villager* villager)
{
	field_0x84 = villager;
	SettingUpState = PFOOTBALL_SETTING_UP_STATE_STARTED;
}

void PFootball::StopSettingUp()
{
	field_0x84 = NULL;
	SettingUpState = PFOOTBALL_SETTING_UP_STATE_NONE;
}

void PFootball::SetSettingUpDone()
{
	SettingUpState = PFOOTBALL_SETTING_UP_STATE_DONE;
}

void PFootball::SetSettingUpStarted()
{
	SettingUpState = PFOOTBALL_SETTING_UP_STATE_STARTED;
}

void PFootball::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(Mesh, NULL, NULL);
	float       scale = GetScale();
	float       yAngle = GetYAngle();
	LH3DObject* object = Game3dObject;
	{
		LHPoint point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(coords, (unsigned long*)&object->color,
		                                                      (unsigned long*)&object->specular);
		object->LH3DObject::SetPosition(point, yAngle, scale);
	}
	Game3dObject->SetShadowOnTexture(true);
	AllocateMultiChild();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}
}

void PFootball::Reset()
{
	PlayState = PFOOTBALL_STATE_WAITING_FOR_PLAYERS;
	SettingUpState = PFOOTBALL_SETTING_UP_STATE_NONE;
	for (int i = 0; i < PFOOTBALL_POSITION_INFO_LAST; i++)
	{
		Players[i] = NULL;
	}
}

bool32_t PFootball::AddPlaytimeVillager(Villager* villager)
{
	return villager->CheckPlaytimeAvailableToPlayPFootball();
}
