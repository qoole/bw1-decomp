#ifndef BW1_DECOMP_VAR_SPEED_VALUE_SPINNER_INCLUDED_H
#define BW1_DECOMP_VAR_SPEED_VALUE_SPINNER_INCLUDED_H

#include "ValueSpinner.h" /* For struct ValueSpinner */

class VarSpeedValueSpinner : public ValueSpinner
{
public:
	VarSpeedValueSpinner() { Speed = VALUE_SPINNER_RISE_PER_SECOND; }

	// BW1W120 00744780 BW1M119 null
	virtual void UpdatePosition(float time) { point.y += time * Speed; }
	// BW1W120 inlined BW1M119 null
	virtual ~VarSpeedValueSpinner() {}

	float Speed; /* 0xa0 */
};

#endif /* BW1_DECOMP_VAR_SPEED_VALUE_SPINNER_INCLUDED_H */
