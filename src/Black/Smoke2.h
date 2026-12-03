#ifndef BW1_DECOMP_SMOKE2_INCLUDED_H
#define BW1_DECOMP_SMOKE2_INCLUDED_H

#include <stdint.h>  /* For uint32_t */
#include <windows.h> /* For min */

#include <Lionhead/LH3DLib/development/LHRandom.h> /* For Random */

#define SMOKE_PARTICLE_COUNT 16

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
			int            brightness = (int)Random(16.0f, 100.0f);
			particle->Colour = (((min(brightness * 2, 255) << 8) | brightness) << 8) | (brightness / 3);
			particle->ScreenX = Random(-0.1f, 1.1f);
			particle->ScreenY = Random(-0.1f, 1.1f);
			particle->Depth = Random(5.0f, 25.0f);
			particle->Shrink = 1.0f - particle->ScreenY + 1.0f;
			particle->Size = Random(4.0f, 8.0f);
			particle->Spin = Random(-2.0f, 2.0f);
			particle->Age = 0.0f;
		}
	}
};

#endif /* BW1_DECOMP_SMOKE2_INCLUDED_H */
