#include "Rank.h"

#include "Living.h"    /* For class Living */
#include "MapCoords.h" /* For struct MapCoords */
#include "RankInfo.h"  /* For class GRankInfo */
#include "Utils.h"     /* For struct GUtils */

GSquadInfo GSquadInfo::Definitions[NUM_SQUAD_INFOS];

GRankInfo GRankInfo::Definitions[NUM_RANK_INFOS];

GSquadInfo* Rank::SquadInfo;
Rank*       Rank::SquadLeader;
uint32_t    Rank::SquadCount;
bool32_t    Rank::CreateRanks;

GRankInfo* Rank::GetInfo()
{
	return &GRankInfo::Definitions[RankType];
}

bool32_t Rank::StartSquad(uint32_t squad_type, bool32_t create_ranks)
{
	SquadCount = 0;
	SquadLeader = NULL;
	SquadInfo = &GSquadInfo::Definitions[squad_type];
	CreateRanks = create_ranks;
	return true;
}

Rank* Rank::AddToSquad(Living* member, Rank* rank)
{
	uint32_t   rankType = SquadInfo->Ranks[SquadCount % SquadInfo->NumRanks];
	GRankInfo* info = &GRankInfo::Definitions[rankType];
	long       angle = 0;
	long       distance = 0;
	MapCoords  pos;

	pos.Clear();
	if (SquadLeader != NULL)
	{
		pos = SquadLeader->Member->Pos;
		if (info->Angle != 0)
		{
			pos.x += GUtils::GetXByAngleHugeDistance(info->Angle, info->Distance);
			pos.z += GUtils::GetZByAngleHugeDistance(info->Angle, info->Distance);
		}
		pos.x +=
			GUtils::GetXByAngleHugeDistance(GAME_ANGLE_HALF_TURN, (SquadCount / SquadInfo->NumRanks) * info->Spacing);
		pos.z +=
			GUtils::GetZByAngleHugeDistance(GAME_ANGLE_HALF_TURN, (SquadCount / SquadInfo->NumRanks) * info->Spacing);
		angle = GUtils::GetAngleFromXZ(SquadLeader->Member->Pos, pos);
		distance = SquadLeader->Member->Pos.GetWholeDistance(pos);
	}
	if (CreateRanks)
	{
		Rank* newRank = NEW(54) Rank(rankType, member, (uint16_t)angle, distance, SquadLeader, true);
		if (newRank != NULL)
		{
			newRank->Index = SquadCount;
			if (SquadCount++ == 0)
			{
				SquadLeader = newRank;
			}
		}
		return newRank;
	}
	rank->Set((uint16_t)angle, distance, SquadLeader);
	if (SquadCount++ == 0)
	{
		SquadLeader = rank;
	}
	return rank;
}

bool32_t Rank::EndSquad()
{
	return true;
}

Rank::Rank(uint32_t rank_type, Living* member, uint32_t angle, long distance, Rank* leader, bool32_t move_member)
{
	MapCoords pos;

	Member.Set(member);
	RankType = rank_type;
	pos.Clear();
	Set(angle, distance, leader);
	if (move_member)
	{
		pos = GetPosition();
		if (Member->IsObjectInMap())
		{
			Member->ActualMoveMapObject(pos);
		}
		else
		{
			Member->Pos = pos;
		}
	}
}

void Rank::Set(uint32_t angle, long distance, Rank* leader)
{
	Angle = angle;
	Distance = distance;
	if (leader != NULL)
	{
		Leader = leader;
	}
	else
	{
		Distance = 0;
		Angle = 0;
		Leader = this;
	}
}

uint32_t Rank::Process()
{
	if (this != Leader.Get())
	{
		if (Leader->Member->IsAvailable() != true)
		{
			return RANK_PROCESS_LEADER_UNAVAILABLE;
		}
		switch (IsInPosition())
		{
		case false:
			MoveToPosition();
			break;
		case true:
			FaceLeaderDirection();
			break;
		}
	}
	return RANK_PROCESS_DONE;
}

int Rank::MoveToPosition()
{
	MapCoords  pos = GetPosition();
	MapCoords* dest = Member->GetDestPos();

	if (pos.x != dest->x || pos.z != dest->z || pos.Altitude() != dest->Altitude())
	{
		Member->SetupMobileMoveToPos(pos);
	}
	return Member->MoveTo();
}

bool32_t Rank::FaceLeaderDirection()
{
	Member->SetGameAngle(Leader->Member->GameAngle);
	return true;
}

MapCoords Rank::GetPosition()
{
	MapCoords pos = Leader->Member->Pos;
	uint16_t  angle = (Leader->Member->GameAngle + Angle) & GAME_ANGLE_MASK;

	pos.x += GUtils::GetXByAngleHugeDistance(angle, Distance);
	pos.z += GUtils::GetZByAngleHugeDistance(angle, Distance);
	return pos;
}

bool32_t Rank::IsInPosition()
{
	uint32_t distance = GetPosition().GetWholeDistance(Member->Pos);

	return Member->speed >= distance;
}
