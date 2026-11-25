#ifndef BW1_DECOMP_MEETING_INCLUDED_H
#define BW1_DECOMP_MEETING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For LHPTR */

// Forward Declares

class Base;
class Dance;
class GPlayer;
class GameThing;
class Town;

enum MEETING_STATE
{
	MEETING_STATE_WAITING,
	MEETING_STATE_FINISHED,
};

class Meeting : public GameThingWithPos
{
public:
	uint8_t             State;     /* 0x28 */
	uint32_t            StartTurn; /* 0x2c */
	uint32_t            Duration;  /* 0x30 */
	LHPTR<Town>         town;      /* 0x34 */
	LHPTR<Dance>        dance;     /* 0x38 */
	LHListNode<Meeting> next;      /* 0x3c */

	// Override methods

	// BW1W120 00606140 BW1M119 inlined
	virtual Town* GetTown() { return town.Get(); }
	// BW1W120 00606150 BW1M119 inlined
	virtual void RemoveDance() { dance = NULL; }
	// BW1W120 00606180 BW1M119 inlined
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00606230 BW1M119 inlined
	virtual GPlayer* GetPlayer();

	// Constructors

	// BW1W120 00606050 BW1M119 null
	Meeting(bool32_t with_dance, uint8_t dance_type, const MapCoords& pos, Town* town, uint32_t duration);

	// Non-virtual methods

	// BW1W120 006061f0 BW1M119 null
	uint32_t Process();
};

#endif /* BW1_DECOMP_MEETING_INCLUDED_H */
