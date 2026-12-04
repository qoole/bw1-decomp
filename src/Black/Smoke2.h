#ifndef BW1_DECOMP_SMOKE2_INCLUDED_H
#define BW1_DECOMP_SMOKE2_INCLUDED_H

#include <stdint.h> /* For uint32_t */
#include <stdlib.h> /* For min */

#include <Lionhead/LH3DLib/development/LHRandom.h> /* For Random */

#define SMOKE_PARTICLE_COUNT 16

#define SMOKE_BRIGHTNESS_MIN 16.0f
#define SMOKE_BRIGHTNESS_MAX 100.0f
#define SMOKE_SCREEN_MIN     -0.1f
#define SMOKE_SCREEN_MAX     1.1f
#define SMOKE_DEPTH_MIN      5.0f
#define SMOKE_DEPTH_MAX      25.0f
#define SMOKE_SIZE_MIN       4.0f
#define SMOKE_SIZE_MAX       8.0f
#define SMOKE_SPIN_RANGE     2.0f

struct SmokeParticle
{
	float    ScreenX;
	float    ScreenY;
	float    Depth;
	float    Size;
	float    Age;
	float    Spin;
	float    Shrink;
	uint32_t Colour;
};

class Smoke2
{
public:
	SmokeParticle Particles[SMOKE_PARTICLE_COUNT];

	// BW1W120 inlined BW1M119 010d3e90
	Smoke2()
	{
		for (int i = 0; i < SMOKE_PARTICLE_COUNT; i++)
		{
			SmokeParticle* particle = &Particles[i];
			int            brightness = (int)Random(SMOKE_BRIGHTNESS_MIN, SMOKE_BRIGHTNESS_MAX);
			particle->Colour = (((min(brightness * 2, 255) << 8) | brightness) << 8) | (brightness / 3);
			particle->ScreenX = Random(SMOKE_SCREEN_MIN, SMOKE_SCREEN_MAX);
			particle->ScreenY = Random(SMOKE_SCREEN_MIN, SMOKE_SCREEN_MAX);
			particle->Depth = Random(SMOKE_DEPTH_MIN, SMOKE_DEPTH_MAX);
			particle->Shrink = 1.0f - particle->ScreenY + 1.0f;
			particle->Size = Random(SMOKE_SIZE_MIN, SMOKE_SIZE_MAX);
			particle->Spin = Random(-SMOKE_SPIN_RANGE, SMOKE_SPIN_RANGE);
			particle->Age = 0.0f;
		}
	}
};

#endif /* BW1_DECOMP_SMOKE2_INCLUDED_H */
