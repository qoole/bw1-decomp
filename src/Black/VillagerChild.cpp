#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "Villager.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMeshExtraMetrics */
#include <Lionhead/LH3DLib/development/LH3DSky.h>  /* For LH3DSky::Time2SkyType */
#include <chlasm/GStates.h>                        /* For enum VILLAGER_STATES */

#include "Abode.h"
#include "Audio.h"
#include "Camera.h"
#include "Creche.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "Global.h"
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"

static float unused;

// The creche is only used while the sky type is at most this.
#define CRECHE_OPEN_MAX_SKY_TYPE 1.2

// How close a child has to be to the creche to count as touching it.
#define CRECHE_TOUCHING_EPSILON 0.001f

// Sound event of the children playing at the creche.
#define CRECHE_SOUND_EVENT_PLAYING 82

// The creche mesh has this many extra positions per promenade route.
#define CRECHE_PROMENADE_ROUTE_LENGTH 5
// A route is walked there and back again.
#define CRECHE_PROMENADE_LAST_STEP (CRECHE_PROMENADE_ROUTE_LENGTH * 2 - 1)

bool32_t Villager::ChildFollowsMother()
{
	MapCoords pos;
	if (CheckChild() == false && CheckChildTownDesires() != true && ChildGotoCreche() == false)
	{
		if (mother != NULL && mother->IsAvailable())
		{
			pos = mother->Pos;
		}
		else if (GetAbode() != NULL)
		{
			pos = GetAbode()->Pos;
		}
		else
		{
			CheckNeedNewAbode();
			return true;
		}
		float angle = GAME_FLOAT_RAND(57, TWO_PI);
		float radius = MetresPerMapCell * 0.5f;
		pos += GUtils::GetPosFromAngle(angle, radius);
		if (pos.IsNavigable())
		{
			SetupMoveToWithHug(pos, VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
			return true;
		}
	}
	return true;
}

uint32_t Villager::ChildGotoCreche()
{
	if (GetTown() != NULL)
	{
		Creche* creche = GetTown()->creche;
		if (creche != NULL && creche->IsFunctional())
		{
			SetupMoveToOnFootpath(*creche, creche->GetDoorPos(), VILLAGER_STATE_CHILD_AT_CRECHE);
			return true;
		}
	}
	return false;
}

// Moves a point by the given offsets on the ground plane.
inline void JitterXZ(LHPoint& point, float dx, float dz)
{
	point.x += dx;
	point.z += dz;
}

void GetNextDstPromemade(Creche* creche, long& promenade, MapCoords* dst, const MapCoords& pos)
{
	long                  route = promenade & 0xffff;
	long                  step = promenade >> 16;
	long                  routeCount = 0;
	LH3DMeshExtraMetrics* metrics = (LH3DMeshExtraMetrics*)creche->Game3dObject->GetMesh()->GetEMetricsData();
	if (metrics != NULL)
	{
		routeCount = metrics->Count / CRECHE_PROMENADE_ROUTE_LENGTH;
	}
	if (pos == creche->GetDoorPos())
	{
		route = GAME_RAND(107, routeCount);
		if (route < 0 || route >= routeCount)
		{
			route = 0;
		}
		step = 0;
	}
	else
	{
		if (route < 0)
		{
			route = 0;
		}
		else if (route >= routeCount)
		{
			route = routeCount - 1;
		}
		step++;
		if (step < 0)
		{
			step = 0;
		}
		else if (step > CRECHE_PROMENADE_LAST_STEP)
		{
			step = 0;
			route = GAME_RAND(129, routeCount);
			if (route < 0 || route >= routeCount)
			{
				route = 0;
			}
		}
	}
	long stop = step;
	if (step >= CRECHE_PROMENADE_ROUTE_LENGTH)
	{
		stop = CRECHE_PROMENADE_LAST_STEP - step;
	}
	if (routeCount != 0)
	{
		LHPoint point;
		creche->Game3dObject->GetExtraPos(route * CRECHE_PROMENADE_ROUTE_LENGTH + stop, &point);
		JitterXZ(point, GAME_FLOAT_RAND(144, 1.0f) - 0.5f, GAME_FLOAT_RAND(144, 1.0f) - 0.5f);
		*dst = MapCoords(point);
	}
	else
	{
		*dst = creche->GetDoorPos();
	}
	promenade = (step << 16) | route;
}

uint32_t Villager::CheckChildTownDesires()
{
	return CheckNeededForTownDesire();
}

bool32_t Villager::ChildAtCreche()
{
	MapCoords pos;
	if (CheckChild() == true)
	{
		return true;
	}
	Town* town = GetTown();
	if (town != NULL)
	{
		if (CheckChildTownDesires() == true)
		{
			return true;
		}
		Creche* creche = town->creche;
		float   skyType = LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
		if (creche != NULL)
		{
			bool32_t open = skyType <= CRECHE_OPEN_MAX_SKY_TYPE && creche->IsFunctional();
			if (!open)
			{
				Abode* abode = GetAbode();
				if (abode != NULL)
				{
					Villager* resident = abode->villagers.head;
					if (resident != NULL && (resident->Flags & VILLAGER_FLAG_AT_HOME))
					{
						GoHome();
						return false;
					}
				}
				else if (creche->IsTouching(this, CRECHE_TOUCHING_EPSILON))
				{
					GetNextDstPromemade(creche, (long&)field_0xc4, &pos, Pos);
					SetupMoveToPos(pos, VILLAGER_STATE_CHILD_AT_CRECHE);
					return false;
				}
				return false;
			}
			LHPoint soundPos;
			long    sound[SOUND_KEY_LENGTH] = {0, 0, IMPACT_SOUND_HITTER_ABODE, 0, CRECHE_SOUND_EVENT_PLAYING};
			creche->Get3DSoundPos(&soundPos);
			LHPoint cameraPos;
			GGame::g_game->GetCamera()->GetPosition(cameraPos);
			float distance = soundPos.GetDistance(cameraPos);
			GGlobal::Global.audio->SamplePlayAnimEffect(
				creche, distance, sound, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), 0, 0.0f, 0.0f);
			GetNextDstPromemade(creche, (long&)field_0xc4, &pos, Pos);
			SetupMoveToPos(pos, VILLAGER_STATE_CHILD_AT_CRECHE);
			return true;
		}
	}
	return false;
}

uint32_t Villager::CheckChild()
{
	if (IsChild() == false)
	{
		return GoHome();
	}
	if (IsMotherAlive() == false)
	{
		mother = NULL;
	}
	if (IsHungry())
	{
		return GoHome();
	}
	return 0;
}

bool32_t Villager::ChildDecideWhatToDo()
{
	if (CheckChild() != true && CheckChildTownDesires() != true && ChildGotoCreche() == false)
	{
		SetTopState(VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	}
	return true;
}

bool32_t Villager::CheckChildActivity()
{
	ChildDecideWhatToDo();
	return 1;
}

bool32_t Villager::ChildBecomesAdult()
{
	mother = NULL;
	CheckNeedNewAbode();
	SetTopState(VILLAGER_STATE_GO_HOME_AND_CHANGE);
	return 1;
}

bool32_t Villager::IsMotherAlive()
{
	Villager* m = mother;
	if (m != NULL && m->IsAvailable() == 1 &&
	    ((const GVillagerInfo*)m->info)->TribeType == ((const GVillagerInfo*)info)->TribeType && m->IsAMother() == 1 &&
	    (m->status & 1) != 1)
	{
		return true;
	}
	return false;
}

bool32_t Villager::CheckNeedNewAbode()
{
	if (!IsChild() && (GetAbode() == NULL || GetAbode()->IsTooCrowded()))
	{
		if (GetTown() != NULL)
		{
			float score = 0.0f;
			if (GetAbode() != NULL)
			{
				score = GetAbode()->CalculateScoreForAddingVillagerToAbode(this);
			}
			Abode* abode = GetTown()->FindAbodeWithSpaceInTown(this, score);
			if (abode != NULL && MoveVillagerToAbode(abode) == true)
			{
				if (IsVillagerAvailable())
				{
					SetTopState(VILLAGER_STATE_GO_HOME);
				}
				return true;
			}
			if (!GetTown()->IsVillagerInHomelessList(this))
			{
				MakeHomeless();
			}
			return true;
		}
		VagrantStart();
		return true;
	}
	return false;
}

bool32_t Villager::MoveVillagerToAbode(Abode* abode)
{
	if (IsChild())
	{
		if (abode->GetRoomLeftForChildren() <= 0)
		{
			return false;
		}
	}
	else
	{
		if (abode->GetRoomLeftForAdults() <= 0)
		{
			return false;
		}
	}
	ForceMoveVillagerToAbode(abode);
	return true;
}

uint32_t Villager::MakeChildOrphaned(Villager* dead_villager)
{
	if (mother == dead_villager)
	{
		if (IsVillagerAvailable())
		{
			SetTopState(VILLAGER_STATE_MORN_DEATH);
		}
		mother = NULL;
		return 1;
	}
	return 0;
}
