#include "WorldRoomCamera.h"

#include "ColourConstants.h" /* For White */

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int param_3, int param_4, const LHCoord& param_5,
                             bool active)
{
	InnerCamera::Update(room, delta_time, param_3, param_4, param_5, active);
}
