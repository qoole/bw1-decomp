#ifndef BW1_DECOMP_HAND_PHYSICS_INFO_INCLUDED_H
#define BW1_DECOMP_HAND_PHYSICS_INFO_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

struct HandPhysicsInfo
{
	LHPoint Velocity;
	LHPoint AngularVelocity;
	LHPoint Position;
	LHPoint Angles;

	// BW1W120 inlined BW1M119 inlined
	HandPhysicsInfo()
	{
		AngularVelocity.x = AngularVelocity.y = AngularVelocity.z = 0.0f;
		Angles.x = Angles.y = Angles.z = 0.0f;
	}
};

#endif /* BW1_DECOMP_HAND_PHYSICS_INFO_INCLUDED_H */
