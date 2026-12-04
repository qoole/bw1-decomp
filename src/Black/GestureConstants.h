#ifndef BW1_DECOMP_GS_CONSTANTS_INCLUDED_H
#define BW1_DECOMP_GS_CONSTANTS_INCLUDED_H

#include "GestureSectorConstants.h"

// A dead, unreferenced 4-byte .bss slot the original emits between
// SECTOR_TOLERANCE (key 335) and SECTOR_ANGLE (key 566); its own name is unknown.
static float GS_TOLERANCE;
static float GS_SPARE;

#endif /* BW1_DECOMP_GS_CONSTANTS_INCLUDED_H */
