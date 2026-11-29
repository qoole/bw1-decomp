#include "WorldRoomCamera.h"

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::g_camera */

#include "ColourConstants.h" /* For White */

void WorldRoomCamera::Init(char* camera_file)
{
	InnerCamera::Init(camera_file);
	ZoomLevel = 0.5f;
	SelectedDoor = -1;
	ZoomVelocity = ZoomProgress = 0.0f;
	Dragging = 0;
	PanZoomer.SetPosition(0.0f);
	ZoomLevelZoomer.SetPosition(ZoomLevel);
}

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
                             bool active)
{
	InnerCamera::Update(room, delta_time, mouse_x, mouse_y, mouse_pos, active);
}

void WorldRoomCamera::UpdateState(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
                                  bool active)
{
	if (RequestedState != State)
	{
		switch (RequestedState)
		{
		case 1:
			LastHighlightedDoor = -1;
			if (ZoomProgress == 1.0f || State != INNER_CAMERA_STATE_FOCUSED)
			{
				ZoomLevel = 0.7f;
				ZoomVelocity = 0.0f;
				Dragging = 0;
				PanZoomer.SetPosition(0.0f);
				ZoomLevelZoomer.SetPosition(ZoomLevel);
			}
			State = RequestedState;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, mouse_x, mouse_y, mouse_pos, active);
}

void WorldRoomCamera::TriggerIntro(bool trigger, Zoomer3d* position, Zoomer3d* focus)
{
	Dragging = 0;
	InnerCamera::TriggerIntro(trigger, position, focus);
	if (trigger)
	{
		float   bestTime = 0.0f;
		float   bestDistance = 1.0e20f;
		LHPoint target = position != NULL ? position->GetCurrentValue() : LHPoint(LH3DTech::g_camera.pos);
		for (float time = 0.0f; time < 3.0f; time += 0.1f)
		{
			InnerCamera::ReloadCamera(NULL);
			LHPoint position;
			LHPoint focus;
			lh3dcamera->GetCamera(NULL, time * 1000.0f, &position, &focus);
			LHPoint delta = position - target;
			float   distance = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
			if (distance < bestDistance)
			{
				bestDistance = distance;
				bestTime = time;
			}
		}
		StateTime = bestTime;
	}
}
