#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureFace.h"

#include <chlasm/CreatureSpec.h> /* For C_FACE_SMILE */

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "Creature3D.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "Rand.h"

#define CREATURE_FACE_TIME_VERY_SHORT 500
#define CREATURE_FACE_TIME_BRIEF      800
#define CREATURE_FACE_TIME_SHORT      1000
#define CREATURE_FACE_TIME_NORMAL     2000
#define CREATURE_FACE_TIME_LONG       3000

#define CREATURE_FACE_DEFAULT_INTERVAL 4.0f
#define NUM_CREATURE_IDLE_FACES        10

CreatureFaceState::CreatureFaceState()
{
	TimeSinceFace = -1;
	FaceInterval = CREATURE_FACE_DEFAULT_INTERVAL;
	RandomOffset = 0;
}

void Creature::SetFaceForMoodFrightened()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SCARED, CREATURE_FACE_TIME_NORMAL);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_OOH, CREATURE_FACE_TIME_VERY_SHORT);
		break;
	}
}

void Creature::SetFaceForMoodInPain()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_NORMAL);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForMoodSad()
{
	physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForMoodIrritable()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_NORMAL);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForMoodLonely()
{
	physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForMoodExhausted()
{
	physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_SHORT);
}

void Creature::SetFaceForMoodHappy()
{
	physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForActionReflectAttitudeToPlayer()
{
	if (mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe >= 0.0f)
	{
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_NORMAL);
	}
	else
	{
		physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_NORMAL);
	}
}

void Creature::SetFaceForActionCuriosity()
{
	switch (mind->FaceState.RandomOffset % 3)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_SHORT);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_AMAZED, CREATURE_FACE_TIME_SHORT);
		break;
	case 2:
		physical->Creature3d->StartFacialAction(C_FACE_AAH, CREATURE_FACE_TIME_BRIEF);
		break;
	}
}

void Creature::SetFaceForActionAnger()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_NORMAL);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForActionFear()
{
	SetFaceForMoodFrightened();
}

void Creature::SetFaceForActionCompassion()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_NORMAL);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_AAH, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForActionPlayfulness()
{
	switch (mind->FaceState.RandomOffset % 2)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_SHORT);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForActionSmile()
{
	physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForActionGrimace()
{
	physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForActionGrowl()
{
	physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_NORMAL);
}

void Creature::SetFaceForActionAmazed()
{
	physical->Creature3d->StartFacialAction(C_FACE_AMAZED, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForActionPuzzled()
{
	physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForActionIdle()
{
	LH3DCreature* creature3d = physical->Creature3d;
	creature3d->StartFacialAction(GAME_RAND(197, NUM_CREATURE_IDLE_FACES) + C_FACE_SMILE, CREATURE_FACE_TIME_LONG);
}
