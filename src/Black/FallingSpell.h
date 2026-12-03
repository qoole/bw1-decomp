#ifndef BW1_DECOMP_FALLING_SPELL_INCLUDED_H
#define BW1_DECOMP_FALLING_SPELL_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint, bool32_t */

// Forward Declares

class CreatureFalling;
class LightBurst;
class Smoke2;
struct LH3DCamera;
struct LH3DSprite;

class FallingSpell
{
public:
	bool32_t         Active;
	CreatureFalling* Creature;
	LH3DCamera*      Camera;
	int              VideoTime;
	LHPoint          SavedSun;
	bool32_t         SmokeActive;
	int              Stage;
	int              SoundStage;
	float            GlowProgress;
	float            GlowAngle;
	float            GlowSize;
	LH3DSprite*      SmokeSprites;
	Smoke2*          Smoke;
	LightBurst*      Burst;

	// BW1W120 00527240 BW1M119 010d2740
	FallingSpell();
	// BW1W120 00527250 BW1M119 010d26b0
	~FallingSpell();

	// BW1W120 00526060 BW1M119 010d3a10
	void Init();
	// BW1W120 005264a0 BW1M119 010d3880
	void Close();
	// BW1W120 00526e00 BW1M119 010d2780
	void Update();
	// BW1W120 005267d0 BW1M119 010d2cc0
	void Draw();
	// BW1W120 00526530 BW1M119 010d34c0
	void DrawGlow();

	// BW1W120 00526480 BW1M119 010d39b0
	static void __stdcall glowcb(void* data);
};

#endif /* BW1_DECOMP_FALLING_SPELL_INCLUDED_H */
