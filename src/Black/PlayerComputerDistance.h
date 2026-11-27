#ifndef BW1_DECOMP_PLAYER_COMPUTER_DISTANCE_INCLUDED_H
#define BW1_DECOMP_PLAYER_COMPUTER_DISTANCE_INCLUDED_H

#include "Player.h"         /* For class GPlayer */
#include "PlayerComputer.h" /* For class GComputerPlayer */
#include "Utils.h"          /* For class GUtils */

inline float GComputerPlayer::GetMaxDistance()
{
	return GetPlayer()->GetInfluencePower() + 1.0f;
}

inline float GComputerPlayer::GetDesireDistanceModifier(float distance, float max_distance)
{
	float modifier = GUtils::GetDistanceModifier(distance, max_distance);
	return modifier;
}

#endif /* BW1_DECOMP_PLAYER_COMPUTER_DISTANCE_INCLUDED_H */
