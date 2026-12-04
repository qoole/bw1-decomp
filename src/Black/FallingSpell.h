#ifndef BW1_DECOMP_FALLING_SPELL_INCLUDED_H
#define BW1_DECOMP_FALLING_SPELL_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint, bool32_t */

#define FALLING_SPELL_MOVIE        "data\\spells\\fall\\fall.bik"
#define FALLING_SPELL_CAMERA       "data\\spells\\fall\\fall.cm2"
#define FALLING_SPELL_CAMERA_SCALE 0.8f
#define FALLING_SPELL_SUN_DISTANCE 1000.0f

#define VIDEO_DEFAULT_FRAME_RATE 24

// Video time (ms) at which each part of the cutscene begins
#define FALLING_SPELL_SMOKE_START_TIME       13450
#define FALLING_SPELL_RUMBLE_START_TIME      17450
#define FALLING_SPELL_FALL_START_TIME        19450
#define FALLING_SPELL_CREATURE_UNFADED_START 19550
#define FALLING_SPELL_CREATURE_UNFADED_END   27350
#define FALLING_SPELL_CREED_START_TIME       31650
#define FALLING_SPELL_SECOND_BLAST_TIME      37750
#define FALLING_SPELL_WHITEOUT_TIME          43900

// Sample numbers in the spell sound bank
#define FALLING_SPELL_SAMPLE_FALL  56
#define FALLING_SPELL_SAMPLE_BLAST 30
#define FALLING_SPELL_CREED_PITCH  133

// Forward Declares

class CreatureFalling;
class LightBurst;
class Smoke2;
struct LH3DCamera;
struct LH3DSprite;

enum FALLING_SPELL_STAGE
{
	FALLING_SPELL_STAGE_INTRO,
	FALLING_SPELL_STAGE_SMOKE,
	FALLING_SPELL_STAGE_BLAST,
	FALLING_SPELL_STAGE_WHITEOUT,
	FALLING_SPELL_STAGE_FADE_IN,
};

enum FALLING_SPELL_SOUND_STAGE
{
	FALLING_SPELL_SOUND_STAGE_NONE,
	FALLING_SPELL_SOUND_STAGE_RUMBLE,
	FALLING_SPELL_SOUND_STAGE_FALL,
	FALLING_SPELL_SOUND_STAGE_CREED,
};

class FallingSpell
{
public:
	bool32_t         Active;
	CreatureFalling* Creature;
	LH3DCamera*      Camera;
	int              VideoTime;
	LHPoint          SavedSun;
	bool32_t         SmokeActive;
	FALLING_SPELL_STAGE       Stage;
	FALLING_SPELL_SOUND_STAGE SoundStage;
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
