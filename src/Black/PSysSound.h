#ifndef BW1_DECOMP_P_SYS_SOUND_INCLUDED_H
#define BW1_DECOMP_P_SYS_SOUND_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint32_t */

#include "PSysBase.h"        /* For struct PSysBase */
#include "PSysSoundAction.h" /* For class PSysSoundAction */

// Forward Declares

class AtomCore;
class Base;
class GameOSFile;
class GameThing;
struct LHPoint;

class PSysSound : public PSysBase
{
public:
	PSysSound*      Previous;
	PSysSound*      Next;
	PSysSoundAction Action;
	float           RepeatTime;
	AtomCore*       Core;
	bool            Stopped;

	// BW1W120 00d4ee80
	static long Count;

	// Override methods

	// BW1W120 006d0f30 BW1M119 0148edc0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PSYS_SOUND; }
	// BW1W120 006d0f40 BW1M119 0148ee00
	virtual char* GetDebugText() { return "SpellSound:"; }
	// BW1W120 006d0fc0 BW1M119 0148f430
	virtual ~PSysSound();
	// BW1W120 006d1000 BW1M119 0148f340
	virtual bool32_t Get3DSoundPos(LHPoint* pos);
	// BW1W120 006d13a0 BW1M119 0148efd0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006d14a0 BW1M119 0148ee40
	virtual bool32_t Save(GameOSFile& file);

	// BW1W120 006d0ee0 BW1M119 0148f690
	PSysSound();
	// BW1W120 006d0f70 BW1M119 0148f550
	PSysSound(AtomCore* core, const PSysSoundAction& action);

	// BW1W120 006d0ec0 BW1M119 inlined
	void Init();
	// BW1W120 006d1090 BW1M119 0148f2b0
	bool IsActive() const;
};

class PSysSoundsInterface
{
public:
	// BW1W120 006d0ea0 BW1M119 0108fd10
	static void Process();
	// BW1W120 006d0eb0 BW1M119 0148f7b0
	static void OnClearMap();
};

static_assert(offsetof(PSysSound, Core) == 0x38, "PSysSound core offset is incorrect");
static_assert(sizeof(PSysSound) == 0x40, "PSysSound size is incorrect");

#endif /* BW1_DECOMP_P_SYS_SOUND_INCLUDED_H */
