#ifndef BW1_DECOMP_SQUAD_INFO_INCLUDED_H
#define BW1_DECOMP_SQUAD_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h" /* For struct GBaseInfo */

#define NUM_SQUAD_INFOS    2
#define MAX_RANKS_IN_SQUAD 5

// Forward Declares

class Base;

class GSquadInfo : public GBaseInfo
{
public:
	uint32_t NumRanks; /* 0x10 */
	uint32_t Ranks[MAX_RANKS_IN_SQUAD];

	// Static data

	// BW1W120 00d4f658
	static GSquadInfo Definitions[NUM_SQUAD_INFOS];

	// Override methods

	// BW1W120 006e07b0 BW1M119 0113c920
	virtual ~GSquadInfo();
	// BW1W120 006e0750 BW1M119 0113cb70
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);
};

#endif /* BW1_DECOMP_SQUAD_INFO_INCLUDED_H */
