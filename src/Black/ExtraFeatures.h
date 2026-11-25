#ifndef BW1_DECOMP_EXTRA_FEATURES_INCLUDED_H
#define BW1_DECOMP_EXTRA_FEATURES_INCLUDED_H

#include <stdint.h> /* For uint32_t */

struct FeatureTableEntry
{
	char Name[256];
	bool AllowedInMultiplayer;
};

// BW1W120 005259d0 BW1M119 015f0a80
bool BWCheckFeatureIsEnabled(char* feature);
// BW1W120 00525a40 BW1M119 015f0560
bool BWCheckFeatureIsEnabled(FeatureTableEntry* entry);
// BW1W120 00525b80 BW1M119 inlined
uint32_t BWGetFeatureChecksum(char* text);

#endif /* BW1_DECOMP_EXTRA_FEATURES_INCLUDED_H */
