#ifndef BW1_DECOMP_CREATURE_FALLING_INCLUDED_H
#define BW1_DECOMP_CREATURE_FALLING_INCLUDED_H

#include "CreatureMorph.h" /* For struct LH3DCreature */

class CreatureFalling : public LH3DCreature
{
public:
	CreatureFalling(LH3DCreature& other, const LHPoint& pos, void* param_3) : LH3DCreature(other, pos, param_3) {}

	// BW1W120 00526490 BW1M119 010d4520
	virtual float GetAltitude(const LHPoint& pos) { return 0.0f; }
};

#endif /* BW1_DECOMP_CREATURE_FALLING_INCLUDED_H */
