#include "WorldRoomCamera.h"

#include "ColourConstants.h" /* For White */

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
                             bool active)
{
	InnerCamera::Update(room, delta_time, mouse_x, mouse_y, mouse_pos, active);
}
