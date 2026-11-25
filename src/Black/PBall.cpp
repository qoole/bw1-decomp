#include "PBall.h"
#include "BallInfo.h"
#include "Utils.h"
#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For operator new(size_t, const char*, uint32_t) */
#include <math.h>                             /* For sin, cos */

static LHListHead<PBall> Balls;
GPBallInfo               GPBallInfo::Infos[1];

PBall::PBall(const MapCoords& coords, const GPBallInfo* info) : MobileObject(coords, info, NULL, 0.0f, 1.0f)
{
	SetLife(1.0f);
	State = PBALL_STATE_FREE;
	Balls.AddToFirst(this);
}

PBall::~PBall() {}

void PBall::Draw()
{
	if (State != PBALL_STATE_HIDDEN)
	{
		MobileObject::Draw();
	}
}

uint32_t PBall::Process()
{
	return 1;
}

PBall* PBall::Create(const MapCoords& coords, const GPBallInfo* info)
{
	PBall* ball = NEW(57) PBall(coords, info);
	if (ball != NULL)
	{
		ball->SetScale(1.0f);
		ball->CallVirtualFunctionsForCreation(coords);
	}
	return ball;
}

void PBall::ProcessBalls()
{
	FOREACH_LH_LIST_HEAD_SAFE(PBall, ball, Balls)
	{
		ball->Process();
	}
}

bool32_t PBall::KickBall(long angle, float speed, float lift)
{
	if (!IsMoving() && IsObjectInMap())
	{
		float   scawenAngle = GUtils::ConvertGameAngleToScawenAngle(angle);
		LHPoint velocity(sin(scawenAngle) * speed, lift, -(cos(scawenAngle) * speed));
		InitialisePhysics(velocity, LHPoint(0.0f, 0.0f, 0.0f), NULL, true, NULL);
		return true;
	}
	return false;
}

bool32_t PBall::KickBall(const MapCoords& destination, float speed, float lift)
{
	int16_t angle = (int16_t)(GUtils::GetAngleFromXZ(Pos, destination) & GAME_ANGLE_MASK);
	return KickBall(angle, speed, lift);
}
