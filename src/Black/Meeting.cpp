#include "GameTimeConstants.h"
#include "Meeting.h"
#include "Dance.h"
#include "DanceInfo.h"
#include "Game.h"
#include "Town.h"

Meeting::Meeting(bool32_t with_dance, uint8_t dance_type, const MapCoords& pos, Town* town, uint32_t duration)
{
	Duration = 0;
	StartTurn = 0;
	State = MEETING_STATE_WAITING;
	this->town = NULL;
	SetPos(pos);
	State = MEETING_STATE_WAITING;
	StartTurn = GGame::g_game->data.GameTurn;
	Duration = duration;
	this->town = town;
	if (with_dance)
	{
		dance = NEW(20) Dance(Pos, &GDanceInfo::Infos[dance_type], this, 0, false, NULL);
	}
	this->town->MeetingList.AddToFirst(this);
}

void Meeting::ToBeDeleted(bool32_t delete_now)
{
	dance->ToBeDeleted(false);
	GetTown()->MeetingList.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

uint32_t Meeting::Process()
{
	uint32_t elapsed = GGame::g_game->data.GameTurn - StartTurn;
	switch (State)
	{
	case MEETING_STATE_WAITING:
		if (elapsed > Duration)
		{
			State = MEETING_STATE_FINISHED;
		}
		break;
	case MEETING_STATE_FINISHED:
		ToBeDeleted(false);
		return 3;
	}
	return 1;
}

GPlayer* Meeting::GetPlayer()
{
	return town->GetPlayer();
}
