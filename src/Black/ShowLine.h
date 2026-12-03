#ifndef BW1_DECOMP_SHOW_LINE_INCLUDED_H
#define BW1_DECOMP_SHOW_LINE_INCLUDED_H

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <re_common.h>                              /* For bool32_t */

struct MapCoords;

#define SHOW_LINE_COLOUR_CHANNEL_MAX        0xff
#define SHOW_LINE_VALUE_TEXT_HEIGHT         10.0f
#define SHOW_LINE_CIRCLE_SEGMENTS_PER_METRE 2.0f
#define SHOW_LINE_CIRCLE_HEIGHT             2.0f
#define SHOW_LINE_TEXT_SIZE_SCREEN_FRACTION 0.02f
#define SHOW_LINE_TEXT_CLIP_BOTTOM          4096.0f
#define SHOW_LINE_HAND_LINE_HEIGHT          2.0f
#define SHOW_LINE_FLASH_PERIOD              10
#define SHOW_LINE_FLASH_LAST_OFF_TURN       4

class ShowLine
{
public:
	enum SHOW_LINE
	{
		SHOW_LINE_START_POS,
		SHOW_LINE_TOWN,
		SHOW_LINE_SELECTED_TOWN,
		SHOW_LINE_PAINT_LINE,
		SHOW_LINE_CLIMATE,
		SHOW_LINE_FOREST,
		SHOW_LINE_TREE,
		SHOW_LINE_INFLUENCE,
		SHOW_LINE_ARENA,
		SHOW_LINE_PLANNED,
		SHOW_LINE_ARTIFACT,
		SHOW_LINE_DEBUG,
		SHOW_LINE_FOOTPATHS,
		SHOW_LINE_SELECTED_FOREST,
		SHOW_LINE_FOOTBALL_DEBUG,
		SHOW_LINE_VILLAGER_VISION,
		SHOW_LINE_SPELL_DISPENSER,
		SHOW_LINE_WORSHIP_SITE_POINTS,
		SHOW_LINE_TOWN_PERCENT_AT_WORSHIP_SITE,
	};

	struct ShowLineItem
	{
		LH3DColor Color;   /* 0x0 */
		char*     Name;    /* 0x4 */
		bool32_t  Enabled; /* 0x8 */
		bool32_t  Flash;   /* 0xc */

		// BW1W120 006481b0 BW1M119 01496e20
		ShowLineItem(const LH3DColor& color, char* name, bool32_t enabled, bool32_t flash)
		{
			Color = color;
			Name = name;
			Enabled = enabled;
		}
	};

	// BW1W120 inlined BW1M119 014967b0
	static ShowLineItem* GetItems();
	// BW1W120 00648670 BW1M119 014960c0
	static LH3DColor GetColor(SHOW_LINE type);
	// BW1W120 006483d0 BW1M119 014961f0
	static void TextLine(SHOW_LINE type, const MapCoords& pos, char* text, float height, LH3DColor* color);
	// BW1W120 00648300 BW1M119 01496560
	static void Line(SHOW_LINE type, const MapCoords& start, const MapCoords& end, float height);
	// BW1W120 00648290 BW1M119 014966a0
	static void Line(SHOW_LINE type, const MapCoords& start, const MapCoords& end, float value, float height);
	// BW1W120 00648210 BW1M119 null
	static void Line(SHOW_LINE type, const MapCoords& pos, float height);
	// BW1W120 006485e0 BW1M119 null
	static void LineFromHand(SHOW_LINE type, const MapCoords& pos);
	// BW1W120 00648380 BW1M119 null
	static void Circle(SHOW_LINE type, const MapCoords& pos, float radius);
	// BW1W120 006485b0 BW1M119 null
	static void Cell(SHOW_LINE type, const MapCoords& pos);
};

#endif /* BW1_DECOMP_SHOW_LINE_INCLUDED_H */
