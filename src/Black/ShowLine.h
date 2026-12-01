#ifndef BW1_DECOMP_SHOW_LINE_INCLUDED_H
#define BW1_DECOMP_SHOW_LINE_INCLUDED_H

struct MapCoords;

class ShowLine
{
public:
	enum SHOW_LINE
	{
		SHOW_LINE_VILLAGER_INTEREST = 11,
	};

	// BW1W120 00648290 BW1M119 014966a0
	static void Line(SHOW_LINE type, const MapCoords& start, const MapCoords& end, float value, float scale);
};

#endif /* BW1_DECOMP_SHOW_LINE_INCLUDED_H */
