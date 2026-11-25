#ifndef BW1_DECOMP_GAME_INFO_INCLUDED_H
#define BW1_DECOMP_GAME_INFO_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <stdint.h>    /* For int32_t, uint32_t, uint8_t */
#include <re_common.h> /* For bool32_t */

#include "Base.h" /* For struct Base */

class GGameInfo : public Base
{
public:
	// BW1W120 008df8e4
	static const float DefaultVisualTimeCycle[3];
	uint8_t            field_0x8;
	uint8_t            field_0x9;
	uint8_t            field_0xa;
	uint8_t            field_0xb;
	uint32_t           TimeScale;
	float              GameTurnsPerYear; /* 0x10 */
	float              GameTurnsPerDay;
	float              SecondsPerGameTurn;
	uint32_t           CurrentYear;
	double             StartGameTurn; /* 0x20 */
	uint32_t           StartYear;
	uint32_t           StartMonth;
	uint32_t           StartDay; /* 0x30 */
	uint32_t           StartHour;
	uint32_t           StartMinute;
	uint32_t           StartSecond;
	uint32_t           MillisecondsPerGameTurn;
	float              VisualTimeScale;
	float              VisualTimeCycleDuration;
	float              VisualTimeCyclePercentageDusk;
	float              VisualTimeCyclePercentageNight;
	uint32_t           field_0x54;

	// Constructors

	// BW1W120 00557730 BW1M119 01301460
	GGameInfo();

	// Non-virtual methods
	// BW1W120 inlined BW1M119 01001310
	uint32_t NumGameTicksPerSecond() { return 1000 / MillisecondsPerGameTurn; }
	// BW1W120 inlined BW1M119 01103280
	uint32_t ConvertRealWorldSecondsToGameTicks(float seconds) { return (uint32_t)(seconds * NumGameTicksPerSecond()); }
	// BW1W120 005575a0 BW1M119 010695d0
	float GetVisualTime();
	// BW1W120 005575b0 BW1M119 013018c0
	void SetVisualTime(float time, float duration);
	// BW1W120 005575e0 BW1M119 010711e0
	bool32_t IsVisualNight();
	// BW1W120 005575d0 BW1M119 01301870
	void ForceVisualTime(float time);
	// BW1W120 00557610 BW1M119 013017e0
	void SetVisualTimeScale(float scale);

	// BW1W120 00557620 BW1M119 013016a0
	void SetVisualTimeCycle(float duration, float percentage_night, float percentage_dusk);
	// BW1W120 005576f0 BW1M119 01301600
	void Reset();
	// BW1W120 005577d0 BW1M119 013012c0
	void SetStartDate(int year, int month, int day);
	// BW1W120 005577f0 BW1M119 01301120
	void SetStartTime(int hour, int minute, int second);
	// BW1W120 00557810
	void SetStartGameTurn();
	// BW1W120 00557910
	float GetSecondsFromStart();
	// BW1W120 00557940 BW1M119 0107afc0
	float GetDaysFromStart();
	// BW1W120 00557950 BW1M119 0108e6d0
	float GetYear();
	// BW1W120 00557960 BW1M119 0107b040
	float GetMonth();
	// BW1W120 005579c0 BW1M119 0107eca0
	float GetDay();
	// BW1W120 00557a20
	float GetSecond();
	// BW1W120 00557a40
	float GetMinute();
	// BW1W120 00557a60
	float GetHour();
	// BW1W120 00557a80 BW1M119 0109bc90
	uint32_t GetSeason();
	// BW1W120 00557ae0 BW1M119 01069510
	float GetIndexBeforeDusk(float duration, float offset);
	// BW1W120 00557b60 BW1M119 0108e730
	void Process();
	// BW1W120 00557ba0 BW1M119 01090ca0
	void Debug();
	// BW1W120 00557bb0 BW1M119 01300b40
	void SetVisualTimeCycleFromMapEditor(float duration, float percentage_night, float percentage_dusk);
};

static_assert(sizeof(GGameInfo) == 0x58, "GGameInfo size is incorrect");

// BW1W120 00d019f8
extern GGameInfo GameInfo;

#endif /* BW1_DECOMP_GAME_INFO_INCLUDED_H */
