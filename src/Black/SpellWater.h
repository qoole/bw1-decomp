#ifndef BW1_DECOMP_SPELL_WATER_INCLUDED_H
#define BW1_DECOMP_SPELL_WATER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "Spell.h" /* For struct Spell */

#define SPELL_WATER_SPIRAL_CELLS      9
#define SPELL_WATER_RIPPLE_COLOURS    5
#define SPELL_WATER_RIPPLE_FRAME      0x30
#define SPELL_WATER_POWER_RADIUS      2.5f
#define SPELL_WATER_DROP_HEIGHT       0.2f
#define SPELL_WATER_CONE_RADIUS_SCALE 0.7f
#define SPELL_WATER_CONE_RADIUS_MIN   0.3f

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class GMagicWaterInfo;
class Reaction;

class SpellWater : public Spell
{
public:
	float     LastRippleTime;         /* 0xec */
	Reaction* PuttingOutFireReaction; /* 0xf0 */

	// Override methods

	// BW1W120 0055d010 BW1M119 015266c0
	virtual char* GetDebugText() { return "SpellWater:"; }
	// BW1W120 007253b0 BW1M119 015267e0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00725420 BW1M119 01526700
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055d000 BW1M119 01526680
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_WATER; }
	// BW1W120 00724ed0 BW1M119 01526a80
	virtual uint32_t Process();

	// BW1W120 inlined BW1M119 inlined
	SpellWater() { SetToZero(); }

	// BW1W120 inlined BW1M119 inlined
	SpellWater(MAGIC_TYPE type, GameThing* creator) : Spell(type, creator) { SetToZero(); }

	// BW1W120 00724ec0 BW1M119 01527090
	void SetToZero();
	// BW1W120 00724eb0 BW1M119 015270e0
	GMagicWaterInfo* GetMagicInfo();
};

#endif /* BW1_DECOMP_SPELL_WATER_INCLUDED_H */
