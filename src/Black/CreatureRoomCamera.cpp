#include "CreatureRoomCamera.h"

#include <math.h> /* For cos */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */

#include "Camera.h"            /* For class GCamera */
#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Game.h"              /* For GGame::g_game */
#include "Temple.h"            /* For struct Temple */
#include "TempleRoom.h"        /* For struct InnerRoom */

void CreatureRoomCamera::Init(char* param_1)
{
	InnerCamera::Init(param_1);
	LastHitDoor = -1;
	FocusedSubMesh = -1;
	ZoomProgress = 0.0f;
	TransitionTime = 0.0f;
	TransitionDuration = 0.0f;
	FocusedGroup = -1;
	Pitch = 0.0f;
	Heading = 0.0f;
	TargetPitch = 0.0f;
	TargetHeading = 0.0f;
}

void CreatureRoomCamera::Close()
{
	InnerCamera::Close();
}

void CreatureRoomCamera::Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
                                bool param_6)
{
	InnerCamera::Update(param_1, param_2, param_3, param_4, param_5, param_6);
}

void CreatureRoomCamera::UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4,
                                     const LHCoord& param_5, bool param_6)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_BROWSE:
			FocusedSubMesh = -1;
			lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &TargetPosition, &TargetFocus);
			SavedPosition = TargetPosition;
			GCamera::GetHeadingAndPitchFromPoints(TargetPosition, TargetFocus, &Heading, &Pitch);
			TargetHeading = Heading;
			TargetPitch = Pitch;
			State = NextState;
			PitchSpeed = 0.0f;
			HeadingSpeed = 0.0f;
			TransitionTime = 0.0f;
			TransitionDuration = 0.0f;
			FocusedGroup = -1;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(param_1, param_2, param_3, param_4, param_5, param_6);
}

static LHPoint FocusDummiesFoc(229.0f, 2.0f, -40.0f);
static LHPoint FocusPlinthsFoc(207.0f, 2.0f, -11.0f);

void CreatureRoomCamera::FocusOnGroup(InnerRoom* room, int group)
{
	if (group != 4)
	{
		if (group == 5)
		{
			FocusPosition = FocusDummiesFoc;
			FocusFocus = FocusPlinthsFoc;
			Temple::FadeLevel = 0.0f;
			Temple::FadeTarget = 1.0f;
			Temple::FadeColour = 0xFFFFFFFF;
			Temple::FadeCount = 0;
		}
		else
		{
			room->Mesh->GetSizeEMetricsData();
			room->Object->GetExtraPos(group + 0x2b, &FocusFocus);
			room->Object->GetExtraPos(group + 0x30, &FocusPosition);
		}
		if (!GGame::g_game->temple->HelpSuppressed)
		{
			if (group == 2)
			{
				Temple::StartTempleScript("CitadelCreatureRoomAttackDummies");
			}
			else if (group == 3)
			{
				Temple::StartTempleScript("CitadelCreatureRoomMagicPlinths");
			}
		}
		TransitionDuration = 1.0f;
		FocusedGroup = group;
	}
}

void CreatureRoomCamera::CalcPosFoc(LHPoint* position, LHPoint* focus, InnerRoom* room)
{
	LHPoint pos = SavedPosition;
	LHPoint foc;
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&foc, pos, 20.0f, Heading, Pitch);
	foc = foc - pos + pos;
	if (TransitionTime != 0.0f)
	{
		float t = TransitionTime;
		pos = pos + (FocusPosition - pos) * t;
		foc = foc + (FocusFocus - foc) * t;
		if (t == 1.0f)
		{
			GCamera::GetHeadingAndPitchFromPoints(SavedPosition, foc, &Heading, &Pitch);
		}
	}
	if (ZoomProgress > 0.0f)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		float   t = (1.0f - cos(ZoomProgress * 1.5707964f)) * 0.5f;
		LHPoint dpos = LHPoint(ZoomedPosition.x - pos.x, ZoomedPosition.y - pos.y, ZoomedPosition.z - pos.z) * t;
		pos.Add(dpos);
		LHPoint dfoc = LHPoint(ZoomedFocus.x - foc.x, ZoomedFocus.y - foc.y, ZoomedFocus.z - foc.z) * t;
		foc.Add(dfoc);
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*position = pos;
	*focus = foc;
}
