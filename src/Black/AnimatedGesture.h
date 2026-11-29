#ifndef BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H
#define BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE */

struct LHPoint;
struct LHRegionF;

class AnimatedGesture
{
public:
	// BW1W120 0068c0e0 BW1M119 inlined
	AnimatedGesture();

	// BW1W120 0068c340 BW1M119 0140da40
	void LoadFromFile(GESTURE_TYPE type);
	// BW1W120 0068c140 BW1M119 inlined
	void FitRegion(LHRegionF* region);
	// BW1W120 0068c1d0 BW1M119 0140e130
	void GetPointAtFrac(float frac, LHPoint* point);
	// BW1W120 0068c2f0 BW1M119 inlined
	void GetPoint(long index, LHPoint* point);
	// BW1W120 0068c320 BW1M119 inlined
	float GetTotalDistance();
	// BW1W120 0068c330 BW1M119 inlined
	long GetNumPoints();

	LHPoint* Points;
	long     NumPoints;
	float    TotalDistance;
	float    AspectRatio;
	float    MaxX;
	float    MinX;
	float    MaxY;
	float    MinY;
};

class AnimatedGestures
{
public:
	// BW1W120 0068c650 BW1M119 0140d950
	static AnimatedGesture* GetGesture(GESTURE_TYPE type);
	// BW1W120 0068c110 BW1M119 0140e1e0
	static float RelativeTotalDistance(GESTURE_TYPE type);
};

#endif /* BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H */
