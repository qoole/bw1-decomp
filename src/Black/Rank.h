#ifndef BW1_DECOMP_RANK_INCLUDED_H
#define BW1_DECOMP_RANK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t */

#include <re_common.h> /* For bool32_t */

#include "Base.h"      /* For struct Base */
#include "LHPTR.h"     /* For class LHPTR */
#include "SquadInfo.h" /* For class GSquadInfo */

#define RANK_PROCESS_DONE               1
#define RANK_PROCESS_LEADER_UNAVAILABLE 0x1d

// Forward Declares

class GRankInfo;
class Living;
struct MapCoords;

class Rank : public Base
{
public:
	LHPTR<Living> Member; /* 0x8 */
	LHPTR<Rank>   Leader;
	uint32_t      RankType; /* 0x10 */
	long          Distance;
	uint16_t      Angle; /* 0x18 */
	uint32_t      Index;

	// Static data

	// BW1W120 00d4f5bc
	static GSquadInfo* SquadInfo;
	// BW1W120 00d4f5b8
	static Rank* SquadLeader;
	// BW1W120 00d4f5b4
	static uint32_t SquadCount;
	// BW1W120 00d4f5b0
	static bool32_t CreateRanks;

	// Override methods

	// BW1W120 006e0b80 BW1M119 null
	virtual ~Rank() {}

	// Static methods

	// BW1W120 006e08b0 BW1M119 null
	static bool32_t StartSquad(uint32_t squad_type, bool32_t create_ranks);
	// BW1W120 006e08e0 BW1M119 null
	static Rank* AddToSquad(Living* member, Rank* rank);
	// BW1W120 006e0ab0 BW1M119 null
	static bool32_t EndSquad();

	// Constructors

	// BW1W120 006e0ac0 BW1M119 null
	Rank(uint32_t rank_type, Living* member, uint32_t angle, long distance, Rank* leader, bool32_t move_member);

	// Non-virtual methods

	// BW1W120 006e0890 BW1M119 null
	GRankInfo* GetInfo();
	// BW1W120 006e0bb0 BW1M119 null
	void Set(uint32_t angle, long distance, Rank* leader);
	// BW1W120 006e0be0 BW1M119 null
	uint32_t Process();
	// BW1W120 006e0c30 BW1M119 null
	int MoveToPosition();
	// BW1W120 006e0c90 BW1M119 null
	bool32_t FaceLeaderDirection();
	// BW1W120 006e0cb0 BW1M119 null
	MapCoords GetPosition();
	// BW1W120 006e0d20 BW1M119 null
	bool32_t IsInPosition();
};

#endif /* BW1_DECOMP_RANK_INCLUDED_H */
