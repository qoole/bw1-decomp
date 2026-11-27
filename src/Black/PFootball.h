#ifndef BW1_DECOMP_P_FOOTBALL_INCLUDED_H
#define BW1_DECOMP_P_FOOTBALL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For PFOOTBALL_POSITION_INFO_LAST */

#include "LHPTR.h"                /* For LHPTR */
#include "MultiMapFixed.h"        /* For struct MultiMapFixed */
#include "PlannedMultiMapFixed.h" /* For struct PlannedMultiMapFixed */

// Forward Declares

class Base;
class GPFootballInfo;
class GPlayer;
class GameThing;
struct LH3DMesh;
class LHOSFile;
struct MapCoords;
class Object;
class Town;
class Villager;

// fabricated enumerator names
enum PFOOTBALL_STATE
{
	PFOOTBALL_STATE_NONE = 0x0,
	PFOOTBALL_STATE_WAITING_FOR_PLAYERS = 0x1,
	PFOOTBALL_STATE_FULL = 0x2,
	PFOOTBALL_STATE_STARTED = 0x3,
};

// fabricated enumerator names
enum PFOOTBALL_SETTING_UP_STATE
{
	PFOOTBALL_SETTING_UP_STATE_NONE = 0x0,
	PFOOTBALL_SETTING_UP_STATE_STARTED = 0x1,
	PFOOTBALL_SETTING_UP_STATE_DONE = 0x2,
};

class PPlannedFootball : public PlannedMultiMapFixed
{
public:
	LHPTR<Town> town;

	// Override methods

	// BW1W120 00643780 BW1M119 inlined
	virtual void ToBeDeleted(int delete_now);
	// BW1W120 006437b0 BW1M119 inlined
	virtual MultiMapFixed* CreatePlanned(float food);

	// Constructors

	// BW1W120 00643710 BW1M119 inlined
	PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
	                 float food);

	// Non-virtual methods

	// BW1W120 006437a0 BW1M119 inlined
	GPFootballInfo* GetInfo();
};
static_assert(sizeof(PPlannedFootball) == 0x4c, "Data type is of wrong size");

class PFootball : public MultiMapFixed
{
public:
	uint32_t        PlayState;      /* PFOOTBALL_STATE */
	uint32_t        SettingUpState; /* PFOOTBALL_SETTING_UP_STATE */
	LHPTR<Villager> field_0x84;
	LHPTR<Town>     town;
	LHPTR<Villager> Players[PFOOTBALL_POSITION_INFO_LAST];
	uint8_t         field_0xb4[0x8];

	// Override methods

	// BW1W120 006439c0 BW1M119 inlined
	virtual ~PFootball();
	// BW1W120 006438e0 BW1M119 inlined
	virtual GPlayer* GetPlayer() { return NULL; }
	// BW1W120 006438f0 BW1M119 inlined
	virtual bool32_t IsRepaired() { return GetPercentRepaired() >= 1.0f; }
	// BW1W120 00643910 BW1M119 inlined
	virtual bool32_t IsBuilt()
	{
		if ((FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
		{
			return false;
		}
		return GetPercentBuilt() >= 1.0f;
	}
	// BW1W120 00643940 BW1M119 inlined
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1W120 00643950 BW1M119 inlined
	virtual bool32_t IsPlaytimeStructure() { return true; }
	// BW1W120 00643960 BW1M119 inlined
	virtual bool32_t IsPlaytimeStarted() { return PlayState == PFOOTBALL_STATE_STARTED; }
	// BW1W120 00643970 BW1M119 inlined
	virtual void SetTown(Town* town_) { town = town_; }
	// BW1W120 00643980 BW1M119 inlined
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords) { return 0; }
	// BW1W120 00643a60 BW1M119 inlined
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1W120 00643fd0 BW1M119 inlined
	virtual void Draw();
	// BW1W120 00644030 BW1M119 inlined
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00644200 BW1M119 inlined
	virtual bool32_t AddPlaytimeVillager(Villager* villager);

	// Constructors

	// BW1W120 00643820 BW1M119 inlined
	PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale, float food);

	// Static data

	// BW1W120 00d46d78
	static LH3DMesh* Mesh;

	// Static methods

	// BW1W120 006439f0 BW1M119 inlined
	static PFootball* Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
	                         float scale, float food);

	// Non-virtual methods

	// BW1W120 00643ad0 BW1M119 inlined
	int AddPlayer(Villager* villager);
	// BW1W120 00643b10 BW1M119 inlined
	int GetPlayerIndex(Villager* villager);
	// BW1W120 00643b30 BW1M119 inlined
	MapCoords GetPlayerPosition(Villager* villager);
	// BW1W120 00643bd0 BW1M119 inlined
	MapCoords GetRandomEdgePosition();
	// BW1W120 00643c10 BW1M119 inlined
	bool32_t IsSettingUpDone();
	// BW1W120 00643c30 BW1M119 inlined
	bool32_t GetOpposingGoalDistanceAndAngle(Villager* villager, int* distance, long* angle);
	// BW1W120 00643d10 BW1M119 inlined
	Villager* GetNearestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643dc0 BW1M119 inlined
	Villager* GetNearestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643e70 BW1M119 inlined
	Villager* GetFurthestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643f20 BW1M119 inlined
	Villager* GetFurthestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643fe0 BW1M119 inlined
	void StartSettingUp(Villager* villager);
	// BW1W120 00644000 BW1M119 inlined
	void StopSettingUp();
	// BW1W120 00644010 BW1M119 inlined
	void SetSettingUpDone();
	// BW1W120 00644020 BW1M119 inlined
	void SetSettingUpStarted();
	// BW1W120 006441d0 BW1M119 inlined
	void Reset();
};
static_assert(sizeof(PFootball) == 0xbc, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_FOOTBALL_INCLUDED_H */
