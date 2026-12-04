#include "GameTimeConstants.h"
#include "Villager.h"

#include <math.h> /* For sqrt */

#include "Ball.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"
#include "MapCoordsMeters.h"
#include "Object.h"
#include "Rand.h"
#include "Utils.h" /* For GUtils */

#define FOOTBALL_DRIBBLE_MAX_DISTANCE           40.0f
#define FOOTBALL_DRIBBLE_MIN_PRIORITY           0.1f
#define FOOTBALL_MOVE_TO_BE_PASSED_MAX_DISTANCE 20.0f
#define FOOTBALL_MOVE_TO_BE_PASSED_MAX_PRIORITY 0.2f
#define FOOTBALL_QUITE_NEAR_BALL_DISTANCE       5.0f
#define FOOTBALL_AT_HOME_DISTANCE               2.0f
#define FOOTBALL_PASS_MIN_DISTANCE              1.0f
#define FOOTBALL_MOVE_TO_BALL_MIN_DISTANCE      1.0f
#define FOOTBALL_GOALIE_PASS_HOME_DISTANCE      10.0f
#define FOOTBALL_GOALIE_LOOK_TURNS              20
#define FOOTBALL_GOALIE_LOOK_DISTANCE           6.0f
#define FOOTBALL_GO_HOME_MAX_DISTANCE           20.0f
#define FOOTBALL_GO_HOME_MIN_PRIORITY           0.1f
#define FOOTBALL_IDLE_MIN_BALL_DISTANCE         10.0f
#define FOOTBALL_IDLE_MAX_BALL_DISTANCE         40.0f
#define FOOTBALL_IDLE_MAX_HOME_DISTANCE         10.0f

// BW1W120 0075d130 BW1M119 0158c600
void Villager::AssignFootballSubState()
{
	switch ((uint8_t)GetFinalState())
	{
	case VILLAGER_STATE_FOOTBALL_ATTACKER:
		AssignFootballAttackerSubState();
		break;
	case VILLAGER_STATE_FOOTBALL_GOALIE:
		AssignFootballGoalieSubState();
		break;
	case VILLAGER_STATE_FOOTBALL_DEFENDER:
		AssignFootballDefenderSubState();
		break;
	}
}

// BW1W120 0075d2d0 BW1M119 0158a890
void Villager::FootballAttackerShootProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			football->PerturbTarget(&goalPos, this);
			ball->KickBallAtDestination(goalPos, GAME_FLOAT_RAND(153, 4.0f) + 12.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

// BW1W120 0075d3a0 BW1M119 0158a670
void Villager::FootballAttackerPassProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			long teamIndex = football->GetHowCloseToGoalIndex(this) - 1;
			if (teamIndex >= 0)
			{
				Villager* teamMate =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(teamIndex);
				MapCoords target = teamMate->Pos;
				if (teamMate->IsMoving())
				{
					target = *teamMate->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, target) > FOOTBALL_PASS_MIN_DISTANCE)
				{
					ball->KickBallAtDestination(target, GAME_FLOAT_RAND(181, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

// BW1W120 0075d500 BW1M119 0158a420
void Villager::FootballAttackerLobNearGoalProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			float     jitterX = GAME_FLOAT_RAND(199, 4.0f) - 2.0f;
			goalPos.SetMetersX(goalPos.MetersX() + jitterX);
			float jitterZ = GAME_FLOAT_RAND(200, 4.0f) - 2.0f;
			goalPos.SetMetersZ(goalPos.MetersZ() + jitterZ);
			MapCoords kickPos = goalPos;
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(203, 1.0f) + 3.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

// BW1W120 0075da90 BW1M119 01589ce0
void Villager::FootballAttackerGoToBallProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((((Ball*)football->GetBall())->Flags & 0x40) && GAME_RAND(265, 3) != 0)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_ATTACKER);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject((Object*)football->GetBall(), VILLAGER_STATE_FOOTBALL_ATTACKER);
}

// BW1W120 0075d670 BW1M119 0158a120
void Villager::FootballAttackerDribbleProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			LHPoint myPoint = Pos.GetLHPoint();
			LHPoint goalPoint = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this)).GetLHPoint();
			float   dx = goalPoint.x - myPoint.x;
			float   dy = goalPoint.y - myPoint.y;
			float   dz = goalPoint.z - myPoint.z;
			float   dist = (float)sqrt(dy * dy + dx * dx + dz * dz);
			if (dx != 0.0f || dy != 0.0f || dz != 0.0f)
			{
				float invLen = 1.0f / (float)sqrt(dy * dy + dx * dx + dz * dz);
				dx *= invLen;
				dy *= invLen;
				dz *= invLen;
			}
			dist *= 0.2;
			LHPoint kickPoint;
			kickPoint.x = myPoint.x + dx * dist;
			kickPoint.y = myPoint.y + dy * dist;
			kickPoint.z = myPoint.z + dz * dist;
			MapCoords kickPos(kickPoint);
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(226, 1.0f) + 6.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

// BW1W120 0075db80 BW1M119 01589bd0
void Villager::FootballAttackerGoHomeProcess(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(homePos, VILLAGER_STATE_FOOTBALL_ATTACKER);
	FootballSubStateDone = true;
}
// BW1W120 0075dbd0 BW1M119 01589b00
void Villager::FootballAttackerIdleProcess(Football* football)
{
	LookAtObject((GameThingWithPos*)football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
	football->IsPlayerOnHomeTeam(this);
	if (TurnsUntilNextStateChange >= 600 || (uint32_t)football->GetHowCloseToBallIndex(this) < 2)
	{
		FootballSubStateDone = true;
	}
}

// BW1W120 0075dd80 BW1M119 01589820
float Villager::FootballAttackerPassPriority(Football* football)
{
	if (football->GetHowCloseToGoalIndex(this) - 1 >= 0)
	{
		return GAME_FLOAT_RAND(331, 0.2f) + 0.8f;
	}
	return 0.0;
}

// BW1W120 0075ddc0 BW1M119 015897c0
float Villager::FootballAttackerLobNearGoalPriority(Football* football)
{
	return 0.0;
}

// BW1W120 0075ddd0 BW1M119 01589680
float Villager::FootballAttackerDribblePriority(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
	float     distance = GUtils::GetDistanceInMetres(Pos, goalPos);
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	else if (distance > FOOTBALL_DRIBBLE_MAX_DISTANCE)
	{
		distance = FOOTBALL_DRIBBLE_MAX_DISTANCE;
	}
	float priority = distance / FOOTBALL_DRIBBLE_MAX_DISTANCE;
	if (priority < FOOTBALL_DRIBBLE_MIN_PRIORITY)
	{
		priority = FOOTBALL_DRIBBLE_MIN_PRIORITY;
	}
	else if (priority > 1.0f)
	{
		priority = 1.0f;
	}
	return priority;
}

// BW1W120 0075de70 BW1M119 01589590
float Villager::FootballAttackerMoveToBePassedPriority(Football* football)
{
	float distance = GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos);
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	else if (distance > FOOTBALL_MOVE_TO_BE_PASSED_MAX_DISTANCE)
	{
		distance = FOOTBALL_MOVE_TO_BE_PASSED_MAX_DISTANCE;
	}
	float priority = distance / FOOTBALL_MOVE_TO_BE_PASSED_MAX_DISTANCE;
	if (priority < 0.0f)
	{
		priority = 0.0f;
	}
	else if (priority > FOOTBALL_MOVE_TO_BE_PASSED_MAX_PRIORITY)
	{
		priority = FOOTBALL_MOVE_TO_BE_PASSED_MAX_PRIORITY;
	}
	return priority;
}

// BW1W120 0075def0 BW1M119 01589530
float Villager::FootballAttackerGoToBallPriority(Football* football)
{
	return 0.0;
}

// BW1W120 0075df00 BW1M119 015893e0
float Villager::FootballAttackerGoHomePriority(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	float     distance = GUtils::GetDistanceInMetres(Pos, homePos);
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	else if (distance > FOOTBALL_GO_HOME_MAX_DISTANCE)
	{
		distance = FOOTBALL_GO_HOME_MAX_DISTANCE;
	}
	float priority = distance / FOOTBALL_GO_HOME_MAX_DISTANCE;
	if (priority < FOOTBALL_GO_HOME_MIN_PRIORITY)
	{
		priority = FOOTBALL_GO_HOME_MIN_PRIORITY;
	}
	else if (priority > 1.0f)
	{
		priority = 1.0f;
	}
	return priority;
}

// BW1W120 0075dfb0 BW1M119 01589230
float Villager::FootballAttackerIdlePriority(Football* football)
{
	float ballDistance = GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos);
	if (ballDistance < FOOTBALL_IDLE_MIN_BALL_DISTANCE)
	{
		ballDistance = FOOTBALL_IDLE_MIN_BALL_DISTANCE;
	}
	else if (ballDistance > FOOTBALL_IDLE_MAX_BALL_DISTANCE)
	{
		ballDistance = FOOTBALL_IDLE_MAX_BALL_DISTANCE;
	}
	float     ballFactor = (ballDistance - FOOTBALL_IDLE_MIN_BALL_DISTANCE) / FOOTBALL_IDLE_MAX_BALL_DISTANCE;
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	float     homeDistance = GUtils::GetDistanceInMetres(Pos, homePos);
	if (homeDistance < 0.0f)
	{
		homeDistance = 0.0f;
	}
	else if (homeDistance > FOOTBALL_IDLE_MAX_HOME_DISTANCE)
	{
		homeDistance = FOOTBALL_IDLE_MAX_HOME_DISTANCE;
	}
	float priority = (1.0f - homeDistance / FOOTBALL_IDLE_MAX_HOME_DISTANCE) * ballFactor;
	if (priority < 0.0f)
	{
		priority = 0.0f;
	}
	else if (priority > 1.0f)
	{
		priority = 1.0f;
	}
	return priority;
}

// BW1W120 0075e210 BW1M119 01587450
void Villager::FootballDefenderSaveProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			float     jitterX = GAME_FLOAT_RAND(489, 10.0f) - 5.0f;
			goalPos.SetMetersX(goalPos.MetersX() + jitterX);
			float jitterZ = GAME_FLOAT_RAND(490, 10.0f) - 5.0f;
			goalPos.SetMetersZ(goalPos.MetersZ() + jitterZ);
			MapCoords kickPos = goalPos;
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(492, 3.0f) + 8.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

// BW1W120 0075e370 BW1M119 015873e0
void Villager::FootballDefenderClearProcess(Football* football)
{
	FootballDefenderSaveProcess(football);
}

// BW1W120 0075e380 BW1M119 015870e0
void Villager::FootballDefenderDribbleProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			LHPoint myPoint = Pos.GetLHPoint();
			LHPoint goalPoint = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this)).GetLHPoint();
			float   dx = goalPoint.x - myPoint.x;
			float   dy = goalPoint.y - myPoint.y;
			float   dz = goalPoint.z - myPoint.z;
			float   dist = (float)sqrt(dy * dy + dx * dx + dz * dz);
			if (dx != 0.0f || dy != 0.0f || dz != 0.0f)
			{
				float invLen = 1.0f / (float)sqrt(dy * dy + dx * dx + dz * dz);
				dx *= invLen;
				dy *= invLen;
				dz *= invLen;
			}
			dist *= 0.2;
			LHPoint kickPoint;
			kickPoint.x = myPoint.x + dx * dist;
			kickPoint.y = myPoint.y + dy * dist;
			kickPoint.z = myPoint.z + dz * dist;
			MapCoords kickPos(kickPoint);
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(520, 1.0f) + 6.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

// BW1W120 0075e560 BW1M119 01587020
void Villager::FootballDefenderMarkProcess(Football* football)
{
	Object* mark_target = football->MarkTargets[football->IsPlayerOnHomeTeam(this)];
	if (mark_target != NULL)
	{
		StartMoveToObject(mark_target, VILLAGER_STATE_FOOTBALL_DEFENDER);
	}
	FootballSubStateDone = true;
}

// BW1W120 0075e5a0 BW1M119 01586e70
void Villager::FootballDefenderGoToBallProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((((Ball*)football->GetBall())->Flags & 0x40) && GAME_RAND(549, 3) != 0)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_DEFENDER);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject((Object*)football->GetBall(), VILLAGER_STATE_FOOTBALL_DEFENDER);
}

// BW1W120 0075e690 BW1M119 01586d60
void Villager::FootballDefenderGoHomeProcess(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(homePos, VILLAGER_STATE_FOOTBALL_DEFENDER);
	FootballSubStateDone = true;
}

// BW1W120 0075e6e0 BW1M119 01586c90
void Villager::FootballDefenderIdleProcess(Football* football)
{
	LookAtObject((GameThingWithPos*)football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
	football->IsPlayerOnHomeTeam(this);
	if (TurnsUntilNextStateChange >= 600 || (uint32_t)football->GetHowCloseToBallIndex(this) < 2)
	{
		FootballSubStateDone = true;
	}
}

// BW1W120 0075e730 BW1M119 01586a70
void Villager::FootballDefenderPassProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			long teamIndex = football->GetHowCloseToGoalIndex(this) - 1;
			if (teamIndex >= 0)
			{
				Villager* teamMate =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(teamIndex);
				MapCoords target = teamMate->Pos;
				if (teamMate->IsMoving())
				{
					target = *teamMate->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, target) > FOOTBALL_PASS_MIN_DISTANCE)
				{
					ball->KickBallAtDestination(target, GAME_FLOAT_RAND(597, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

// BW1W120 0075e890 BW1M119 015869f0
float Villager::FootballDefenderSavePriority(Football* football)
{
	return GAME_FLOAT_RAND(615, 0.3f) + 0.7f;
}

// BW1W120 0075e8b0 BW1M119 01586970
float Villager::FootballDefenderClearPriority(Football* football)
{
	return GAME_FLOAT_RAND(622, 0.4f) + 0.6f;
}

// BW1W120 0075e8d0 BW1M119 01586830
float Villager::FootballDefenderDribblePriority(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
	float     distance = GUtils::GetDistanceInMetres(Pos, goalPos);
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	else if (distance > FOOTBALL_DRIBBLE_MAX_DISTANCE)
	{
		distance = FOOTBALL_DRIBBLE_MAX_DISTANCE;
	}
	float priority = distance / FOOTBALL_DRIBBLE_MAX_DISTANCE;
	if (priority < FOOTBALL_DRIBBLE_MIN_PRIORITY)
	{
		priority = FOOTBALL_DRIBBLE_MIN_PRIORITY;
	}
	else if (priority > 1.0f)
	{
		priority = 1.0f;
	}
	return priority;
}

// BW1W120 0075e970 BW1M119 015867c0
float Villager::FootballDefenderMarkPriority(Football* football)
{
	return GAME_FLOAT_RAND(640, 1.0f);
}

// BW1W120 0075e990 BW1M119 01586760
float Villager::FootballDefenderGoToBallPriority(Football* football)
{
	return 0.0;
}

// BW1W120 0075e9a0 BW1M119 015866f0
float Villager::FootballDefenderGoHomePriority(Football* football)
{
	return FootballAttackerGoHomePriority(football);
}

// BW1W120 0075e9b0 BW1M119 01586670
float Villager::FootballDefenderIdlePriority(Football* football)
{
	return 1.0f - FootballDefenderGoHomePriority(football);
}

// BW1W120 0075e9d0 BW1M119 015865d0
float Villager::FootballDefenderPassPriority(Football* football)
{
	if (football->GetHowCloseToGoalIndex(this) - 1 >= 0)
	{
		return GAME_FLOAT_RAND(670, 0.2f) + 0.8f;
	}
	return 0.0;
}

// BW1W120 0075eb70 BW1M119 01584e00
void Villager::FootballGoalieSaveProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			MapCoords target = football->Pos;
			for (int i = 0; i < 3; i++)
			{
				football->PerturbTarget(&target, this);
			}
			ball->KickBallAtDestination(target, GAME_FLOAT_RAND(757, 1.0f) + 9.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballGoalieGoToBallProcess(football);
}

// BW1W120 0075ec50 BW1M119 01584d90
void Villager::FootballGoalieClearProcess(Football* football)
{
	FootballGoalieSaveProcess(football);
}

// BW1W120 0075ec60 BW1M119 01584c90
void Villager::FootballGoalieLookProcess(Football* football)
{
	LookAtObject((GameThingWithPos*)football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
	if (++FootballSubStateTurns > FOOTBALL_GOALIE_LOOK_TURNS)
	{
		FootballSubStateDone = true;
	}
	Ball* ball = football->GetBall();
	if (GUtils::GetDistanceInMetres(ball->Pos, Pos) < FOOTBALL_GOALIE_LOOK_DISTANCE)
	{
		FootballSubStateDone = true;
	}
}

// BW1W120 0075ecd0 BW1M119 01584ae0
void Villager::FootballGoalieGoToBallProcess(Football* football)
{
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((((Ball*)football->GetBall())->Flags & 0x40) && GAME_RAND(796, 10) >= 8u)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_GOALIE);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject(ball, VILLAGER_STATE_FOOTBALL_GOALIE);
}

// BW1W120 0075edb0 BW1M119 015849e0
void Villager::FootballGoalieGoHomeProcess(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(goalPos, VILLAGER_STATE_FOOTBALL_GOALIE);
	FootballSubStateDone = true;
}

// BW1W120 0075ee00 BW1M119 01584970
void Villager::FootballGoalieIdleProcess(Football* football)
{
	FootballGoalieLookProcess(football);
}

// BW1W120 0075ee10 BW1M119 015846c0
void Villager::FootballGoaliePassProcess(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	if (GUtils::GetDistanceInMetres(Pos, homePos) > FOOTBALL_GOALIE_PASS_HOME_DISTANCE)
	{
		FootballSubStateDone = true;
		return;
	}
	Ball* ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			long teamIndex = football->GetHowCloseToGoalIndex(this) - 1;
			if (teamIndex >= 0)
			{
				Villager* teamMate =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(teamIndex);
				MapCoords target = teamMate->Pos;
				if (teamMate->IsMoving())
				{
					target = *teamMate->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, target) > FOOTBALL_PASS_MIN_DISTANCE)
				{
					ball->KickBallAtDestination(target, GAME_FLOAT_RAND(846, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballGoalieGoToBallProcess(football);
}

// BW1W120 0075efc0 BW1M119 01584650
float Villager::FootballGoalieSavePriority(Football* football)
{
	return GAME_FLOAT_RAND(864, 1.0f);
}

// BW1W120 0075efe0 BW1M119 015845e0
float Villager::FootballGoalieClearPriority(Football* football)
{
	return GAME_FLOAT_RAND(870, 1.0f);
}

// BW1W120 0075f000 BW1M119 01584570
float Villager::FootballGoalieLookPriority(Football* football)
{
	return GAME_FLOAT_RAND(876, 1.0f);
}

// BW1W120 0075f020 BW1M119 01584510
float Villager::FootballGoalieGoToBallPriority(Football* football)
{
	return 0.0;
}

// BW1W120 0075f030 BW1M119 015844a0
float Villager::FootballGoalieGoHomePriority(Football* football)
{
	return FootballAttackerGoHomePriority(football);
}

// BW1W120 0075f040 BW1M119 01584430
float Villager::FootballGoalieIdlePriority(Football* football)
{
	return 1.0f - FootballGoalieGoHomePriority(football);
}

// BW1W120 0075f060 BW1M119 01584390
float Villager::FootballGoaliePassPriority(Football* football)
{
	return FootballDefenderPassPriority(football);
}

// BW1W120 0075f070 BW1M119 015842c0
bool32_t Villager::FootballerIsTouchingBallPrecondition(Football* football)
{
	return IsTouching((Object*)football->GetBall(), GetHeight());
}

// BW1W120 0075f0a0 BW1M119 015841f0
bool Villager::FootballerIsNotTouchingBallPrecondition(Football* football)
{
	return !IsTouching((Object*)football->GetBall(), GetHeight());
}

// BW1W120 0075f0d0 BW1M119 01584150
bool Villager::FootballerIsNearestBallPrecondition(Football* football)
{
	football->IsPlayerOnHomeTeam(this);
	return football->GetHowCloseToBallIndex(this) == 0;
}

// BW1W120 0075f100 BW1M119 015840a0
bool Villager::FootballerIsNotNearestBallPrecondition(Football* football)
{
	football->IsPlayerOnHomeTeam(this);
	return 0 < (uint32_t)football->GetHowCloseToBallIndex(this);
}

// BW1W120 0075f130 BW1M119 01583fa0
bool32_t Villager::FootballerIsAtHomePrecondition(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	return GUtils::GetDistanceInMetres(Pos, homePos) < FOOTBALL_AT_HOME_DISTANCE;
}

// BW1W120 0075f190 BW1M119 01583e90
bool32_t Villager::FootballerIsNotAtHomePrecondition(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	return GUtils::GetDistanceInMetres(Pos, homePos) > FOOTBALL_AT_HOME_DISTANCE;
}

// BW1W120 0075f1f0 BW1M119 01583de0
bool32_t Villager::FootballerIsQuiteNearBallPrecondition(Football* football)
{
	return GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos) <= FOOTBALL_QUITE_NEAR_BALL_DISTANCE;
}

// BW1W120 0075f230 BW1M119 01583d30
bool32_t Villager::FootballerIsNotQuiteNearBallPrecondition(Football* football)
{
	return GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos) > FOOTBALL_QUITE_NEAR_BALL_DISTANCE;
}

// BW1W120 0075f270 BW1M119 01583c70
bool32_t Villager::StartMoveToPickUpBallForDeadBall()
{
	if (GetFootball() == NULL)
	{
		return false;
	}
	if (GetFootball()->GetBall() == NULL)
	{
		return false;
	}
	Object* ball = GetFootball()->GetBall();
	StartMoveToObject(ball, VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
	return true;
}

// BW1W120 0075f2c0 BW1M119 01583bd0
bool32_t Villager::ArrivedAtPickUpBallForDeadBall()
{
	Football* football = GetFootball();
	LookAtObject(football, LIVING_LOOK_AT_SPEED_FAST);
	SetTopState(VILLAGER_STATE_ARRIVED_AT_PUT_DOWN_BALL_FOR_DEAD_BALL_START);
	return 1;
}

// BW1W120 0075f2f0 BW1M119 01583b60
bool32_t Villager::ArrivedAtPutDownBallForDeadBallStart()
{
	PlayAnimThenSetState(VILLAGER_STATE_ARRIVED_AT_PUT_DOWN_BALL_FOR_DEAD_BALL_END, 1);
	return 1;
}

// BW1W120 0075f300 BW1M119 01583a30
bool32_t Villager::ArrivedAtPutDownBallForDeadBallEnd()
{
	Football* football = GetFootball();
	Ball*     ball = (Ball*)football->GetBall();
	if (IsTouching(ball, GetHeight()))
	{
		float ballAltitude = ball->Pos.altitude;
		if (GetHeight() > ballAltitude)
		{
			ball->KickBallAtDestination(football->Pos, 10.0f, 0);
		}
	}
	StartMoveToObject(ball, VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
	football->SetPlayState(Football::FOOTBALL_STATES_1);
	return 1;
}

// BW1W120 0075f380 BW1M119 015838f0
bool32_t Villager::FootballMoveToBall()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL && GetFootball()->GetBall()->IsAvailable() == true)
	{
		MapCoords* ballDestination = &GetFootball()->GetBall()->Destination;
		if (GUtils::GetDistanceInMetres(ballDestination, GetDestPos()) > FOOTBALL_MOVE_TO_BALL_MIN_DISTANCE)
		{
			goal = *ballDestination;
			InitStepsXZ();
		}
		int result = MoveTo();
		if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		{
			SetTopStateToFinal();
		}
		return result;
	}
	return DecideWhatToDo();
}
