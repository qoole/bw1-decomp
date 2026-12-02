#include "ChallengeRoomCamera.h"

#include <math.h> /* For cos, exp */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For atan360 */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */

#include "ColourConstants.h" /* For White */
#include "ControlMap.h"      /* For struct ControlMap */
#include "Game.h"            /* For GGame::g_game */
#include "HelpText.h"        /* For struct HelpTextDataBase */
#include "Script.h"          /* For class GScript */
#include "Temple.h"          /* For struct Temple */
#include "TempleRoom.h"      /* For struct InnerRoom */
#include "UniverseRoom.h"    /* For class UniverseRoom */
#include "alexmfc.h"         /* For struct SetupBox */

void ChallengeRoomCamera::Init(char* camera_file)
{
	ClickConsumed = false;
	InnerCamera::Init(camera_file);
	FocusedSubMesh = -1;
	ZoomProgress = 0.0f;
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	StartPosition = position;
	LHPoint direction = focus - position;
	TargetHeading = atan360(direction.x, direction.z) + HALF_PI_F;
	TargetBlend = CHALLENGE_ROOM_DEFAULT_BLEND;
	TargetZoom = CHALLENGE_ROOM_DEFAULT_ZOOM;
	ZoomMin = CHALLENGE_ROOM_INITIAL_ZOOM_MIN;
	ZoomMax = CHALLENGE_ROOM_INITIAL_ZOOM_MAX;
	ClickedDoor = -1;
	HeadingZoomer.SetPosition(TargetHeading);
	BlendZoomer.SetPosition(TargetBlend);
	ZoomZoomer.SetPosition(TargetZoom);
}

void ChallengeRoomCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	StartPosition = position;
	LHPoint direction = focus - position;
	TargetHeading = atan360(direction.x, direction.z) + HALF_PI_F;
	TargetBlend = CHALLENGE_ROOM_DEFAULT_BLEND;
	TargetZoom = CHALLENGE_ROOM_DEFAULT_ZOOM;
	ClickConsumed = false;
}

void ChallengeRoomCamera::Close()
{
	InnerCamera::Close();
}

void ChallengeRoomCamera::Update(InnerRoom* room, float delta_time, int move_held, int apply_held, const LHCoord& coord,
                                 bool active)
{
	InnerCamera::Update(room, delta_time, move_held, apply_held, coord, active);
}

void ChallengeRoomCamera::UpdateState(InnerRoom* room, float delta_time, int move_held, int apply_held,
                                      const LHCoord& coord, bool active)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_BROWSE:
			FadeTime = 0.0f;
			FocusedSubMesh = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				TargetZoom = CHALLENGE_ROOM_DEFAULT_ZOOM;
			}
			State = INNER_CAMERA_STATE_BROWSE;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, move_held, apply_held, coord, active);
}

void ChallengeRoomCamera::CalcPosFoc(LHPoint* position, LHPoint* focus, InnerRoom* room)
{
	LHPoint foc;
	LHPoint pos;
	pos = CameraPoints[0] + (CameraPoints[1] - CameraPoints[0]) * BlendZoomer.GetCurrentValue();
	foc = CameraPoints[2] + (CameraPoints[3] - CameraPoints[2]) * BlendZoomer.GetCurrentValue();
	LHMatrix matrix;
	matrix.SetRotationY(HeadingZoomer.GetCurrentValue());
	matrix.TransformPoint(pos);
	matrix.TransformPoint(foc);
	if (CameraFlag)
	{
		StartPosition.y = 0.0f;
		pos += StartPosition;
		foc += StartPosition;
	}
	else
	{
		pos += room->Position;
		foc += room->Position;
	}
	pos.y += ZoomZoomer.GetCurrentValue();
	foc.y += ZoomZoomer.GetCurrentValue();
	if (ZoomProgress > 0.0f)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		float t = (1.0f - cos(ZoomProgress * HALF_PI_F)) * 0.5f;
		pos.Add((ZoomedPosition - pos) * t);
		foc.Add((ZoomedFocus - foc) * t);
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*position = pos;
	*focus = foc;
}

void ChallengeRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int move_held, int apply_held,
                                     const LHCoord& coord, bool active)
{
	if (SetupBox::GetCurrentActiveBox() != NULL)
	{
		if (GGame::g_game->GameOverStarted)
		{
			ClickBlocked = false;
			move_held = 0;
			TempleMoveButtonHeld = 0;
			TempleApplyButtonHeld = 0;
		}
	}
	int hit = CalcDoorHit(room, coord, CHALLENGE_ROOM_DOOR_HIT_RADIUS, false);
	HighlightedDoor = hit == RoomType ? hit : -1;
	if (TargetBlend < 0.0f)
	{
		TargetBlend = 0.0f;
	}
	if (TargetBlend > 1.0f)
	{
		TargetBlend = 1.0f;
	}
	if (TargetZoom < ZoomMin)
	{
		TargetZoom = ZoomMin;
	}
	if (TargetZoom > ZoomMax)
	{
		TargetZoom = ZoomMax;
	}
	HeadingZoomer.SetDestination(TargetHeading, 0.2f);
	BlendZoomer.SetDestination(TargetBlend, 0.3f);
	ZoomZoomer.SetDestination(TargetZoom, 0.15f);
	HeadingZoomer.Update(delta_time);
	BlendZoomer.Update(delta_time);
	ZoomZoomer.Update(delta_time);
	CameraUpdated = true;
	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * 0.7f;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}
	float blend =
		(TargetZoom - CHALLENGE_ROOM_INITIAL_ZOOM_MIN) *
			(CHALLENGE_ROOM_ZOOM_BLEND_SCALE / (CHALLENGE_ROOM_INITIAL_ZOOM_MAX - CHALLENGE_ROOM_INITIAL_ZOOM_MIN)) +
		0.2f;
	if (SetupBox::GetCurrentActiveBox() != NULL && !CameraFlag)
	{
		blend = 0.0f;
	}
	TargetBlend = (blend - TargetBlend) * (1.0 - exp(delta_time * -1.0f)) + TargetBlend;
	CalcPosFoc(&TargetPosition, &TargetFocus, room);
	switch (State)
	{
	case INNER_CAMERA_STATE_BROWSE:
		if (FocusedSubMesh >= 0)
		{
			NextState = INNER_CAMERA_STATE_FOCUSED;
		}
		if (move_held)
		{
			if (!ClickConsumed)
			{
				if (ClickHitType == INNER_CAMERA_HIT_FAR || ClickHitType == INNER_CAMERA_HIT_BACKGROUND)
				{
					float angle = ClickHeading - GrabHeading;
					if (angle < -PI_F)
					{
						angle += TWO_PI;
					}
					if (angle > PI_F)
					{
						angle -= TWO_PI;
					}
					TargetHeading = HeadingZoomer.GetCurrentValue() + angle;
					TargetZoom = ClickPitch - GrabPitch + ZoomZoomer.GetCurrentValue();
					MouseX = coord.x;
					MouseY = coord.y;
				}
			}
		}
		else
		{
			ClickConsumed = false;
		}
		if (SetupBox::GetCurrentActiveBox() == NULL)
		{
			Temple* temple = GGame::g_game->temple;
			if (temple->ActiveRoom == temple->rooms[TEMPLE_ROOM_UNIVERSE] &&
			    static_cast<UniverseRoom*>(temple->rooms[TEMPLE_ROOM_UNIVERSE])->ShowHelpText)
			{
				float fade = FadeTime > 0.0f ? (FadeTime < 1.0f ? FadeTime : 1.0f) : 0.0f;
				FadeTime += delta_time;
				TargetHeading += fade * delta_time * CHALLENGE_ROOM_AUTO_TURN_SPEED;
			}
			else
			{
				if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
				{
					TargetHeading += delta_time;
				}
				if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
				{
					TargetHeading -= delta_time;
				}
				TargetBlend = TargetBlend * 2.0f - 1.0f;
				if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
				{
					TargetBlend -= delta_time * CHALLENGE_ROOM_BLEND_SPEED;
					TargetZoom -= TargetBlend * delta_time * CHALLENGE_ROOM_ZOOM_SPEED;
				}
				if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
				{
					TargetBlend += delta_time * CHALLENGE_ROOM_BLEND_SPEED;
					TargetZoom -= TargetBlend * delta_time * CHALLENGE_ROOM_ZOOM_SPEED;
				}
				TargetBlend = TargetBlend * 0.5f + 0.5f;
			}
		}
		else
		{
			float fade = FadeTime > 0.0f ? (FadeTime < 1.0f ? FadeTime : 1.0f) : 0.0f;
			FadeTime += delta_time;
			if (!CameraFlag)
			{
				TargetHeading += fade * delta_time * CHALLENGE_ROOM_AUTO_TURN_SPEED;
			}
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		DragOffset.x *= ZoomProgress;
		DragOffset.y *= ZoomProgress;
		if (!ClickBlocked && move_held && hit == RoomType)
		{
			if (GGame::g_game->GameOverStarted)
			{
				GGame::RequestorBox->Callback = GameOverBoxCallback;
				SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
				GGame::RequestorBox->MessageBoxA(
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_AREYOUSURESTART),
					MSGBOXSTYLE_YES_NO, 0);
				return;
			}
			ClickedDoor = hit;
			DoorPosOffset = CHALLENGE_ROOM_DOOR_POS_OFFSET;
			DoorFocOffset = CHALLENGE_ROOM_DOOR_FOC_OFFSET;
			LHMatrix rotation;
			rotation.SetRotationY(hit * QUARTER_PI_F);
			rotation.TransformPoint(DoorPosOffset);
			rotation.TransformPoint(DoorFocOffset);
			ThroughDoorPosition = (DoorPosOffset + current_pos) * 0.5f;
			ThroughDoorFocus = (DoorFocOffset + CurrentFoc) * 0.5f;
			NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
			TargetRoom = 0;
			ThroughDoorPosition.y = DoorPosOffset.y;
		}
		break;
	case INNER_CAMERA_STATE_FOCUSED:
		if (FocusedSubMesh < 0)
		{
			NextState = INNER_CAMERA_STATE_BROWSE;
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		TargetBlend = 0.5f;
		TargetZoom = current_pos.y;
		ZoomProgress += delta_time * 0.75f;
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (move_held || GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			GGame::g_game->script->StopScript("CitadelChallengeRoomScrollHelp");
			GGame::g_game->script->StopScript("CitadelSaveGameRoomScrollHelp");
			LHPoint pos;
			LHPoint foc;
			pos = current_pos;
			foc = CurrentFoc;
			LHPoint delta(foc.x - pos.x, foc.y - pos.y, foc.z - pos.z);
			NextState = INNER_CAMERA_STATE_BROWSE;
			ClickConsumed = true;
			TargetHeading = atan360(delta.x, delta.z) + HALF_PI_F;
			TargetZoom = ZoomMin;
			TargetBlend = 0.2f;
		}
		break;
	default:
		InnerCamera::UpdateMain(room, delta_time, move_held, apply_held, coord, active);
		break;
	}
}
