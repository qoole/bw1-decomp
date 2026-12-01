#ifndef BW1_DECOMP_STREAM_POINT_INCLUDED_H
#define BW1_DECOMP_STREAM_POINT_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

class GStreamPoint
{
public:
	LHPoint                  Point;
	LHListNode<GStreamPoint> next;

	// BW1W120 00733c10 BW1M119 inlined
	GStreamPoint(LHPoint point) { Point = point; }
	// BW1W120 inlined BW1M119 0115bcf0
	GStreamPoint() {}
};

#endif /* BW1_DECOMP_STREAM_POINT_INCLUDED_H */
