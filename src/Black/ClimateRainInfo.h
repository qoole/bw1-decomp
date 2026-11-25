#ifndef BW1_DECOMP_CLIMATE_RAIN_INFO_INCLUDED_H
#define BW1_DECOMP_CLIMATE_RAIN_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h" /* For struct GBaseInfo */

// Forward Declares

class Base;

class GClimateRainInfo : public GBaseInfo
{
public:
	float MonthRain[12]; /* 0x10 */
	float HourRain[24];  /* 0x40 */
	float field_0xa0;

	// BW1W120 00dcb8d0
	static GClimateRainInfo Info;

	// Override methods

	// BW1W120 00773c90 BW1M119 015aa6e0
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);
};

#endif /* BW1_DECOMP_CLIMATE_RAIN_INFO_INCLUDED_H */
