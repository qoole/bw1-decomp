#ifndef BW1_DECOMP_LIGHT_BURST_INCLUDED_H
#define BW1_DECOMP_LIGHT_BURST_INCLUDED_H

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */

#define LIGHT_BURST_RAY_COUNT 64
#define LIGHT_BURST_RAY_MASK  (LIGHT_BURST_RAY_COUNT - 1)

class LightBurst
{
public:
	float RayLengths[LIGHT_BURST_RAY_COUNT];
	float RayPhases[LIGHT_BURST_RAY_COUNT];
	float RaySpeeds[LIGHT_BURST_RAY_COUNT];
	float RayAmplitudes[LIGHT_BURST_RAY_COUNT];

	LightBurst() { Init(); }

	// BW1W120 00525d30 BW1M119 010d43e0
	void Init();
	// BW1W120 00525df0 BW1M119 010d4010
	void Draw(float x, float y, float depth, float length, float angle, float progress, const LH3DColor& color);
};

#endif /* BW1_DECOMP_LIGHT_BURST_INCLUDED_H */
