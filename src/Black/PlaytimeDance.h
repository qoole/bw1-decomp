#ifndef BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H
#define BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "GameThing.h" /* For struct GameThing */
#include "LHPTR.h"     /* For class LHPTR */

// Forward Declares

class Base;
class Dance;
class GPlaytimeInfo;
class MultiMapFixed;
class Town;
class Villager;
struct MapCoords;

#define PLAYTIME_DESIRE_DIVISOR 10

class PlaytimeElement : public GameThing
{
public:
	bool32_t                   Playing;
	uint32_t                   field_0x18;
	uint32_t                   field_0x1c;
	uint32_t                   NumPlayers;
	uint32_t                   NumPlayersTime;
	uint32_t                   PlayCount;
	uint32_t                   StartTime;
	uint32_t                   EndTime;
	MultiMapFixed*             Structure;
	LHPTR<const GPlaytimeInfo> info;
	Town*                      town;
	LHPTR<Dance>               CurrentDance;

	// BW1W120 inlined BW1M119 inlined
	PlaytimeElement() : Structure(NULL), town(NULL) {}

	// Override methods

	// BW1W120 0066c6b0 BW1M119 inlined
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0066c3e0 BW1M119 inlined
	virtual Town* GetTown();
	// BW1W120 0066c810 BW1M119 inlined
	virtual bool32_t IsFunctional();

	// Non-virtual methods

	// BW1W120 0066c680 BW1M119 null
	void Init(const MapCoords& pos, const GPlaytimeInfo* playtime_info, Town* owner);
	// BW1W120 0066c6d0 BW1M119 null
	bool32_t Process();
	// BW1W120 0066c7b0 BW1M119 null
	void SetNumPlayers(uint32_t num_players);
	// BW1W120 0066c7d0 BW1M119 0111f590
	void SetStructure(MultiMapFixed* structure);
	// BW1W120 0066c860 BW1M119 null
	bool32_t IsInProgress();
	// BW1W120 0066c890 BW1M119 null
	Dance* CreateDance(const MapCoords& pos);
	// BW1W120 0066c920 BW1M119 null
	bool32_t AddPlaytimeVillager(Villager* villager);
	// BW1W120 0066c9d0 BW1M119 0111f460
	MultiMapFixed* GetStructure();
	// BW1W120 0066c9f0 BW1M119 null
	float GetDesire();
	// BW1W120 0066ca40 BW1M119 0111f300
	void AddStructure(MultiMapFixed* structure);
	// BW1W120 0066caa0 BW1M119 0111f250
	void RemoveStructure(MultiMapFixed* structure);
	// BW1W120 0066cad0 BW1M119 null
	int ConvertToPlanned();

	// BW1W120 inlined BW1M119 null
	bool32_t operator<(PlaytimeElement& other) { return GetDesire() > other.GetDesire(); }
};

#endif /* BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H */
