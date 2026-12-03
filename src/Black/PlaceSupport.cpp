#include "ShowLine.h"

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "ColourConstants.h"
#include "EditorIconBase.h"
#include "Game.h"
#include "GameTimeConstants.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LandscapeConstants.h"
#include "MapAreaSelection.h"
#include "MapCoords.h"

static LH3DColor DebugColor(0x7c, 0x2b, 0x40);

static ShowLine::ShowLineItem Items[] = {
	ShowLine::ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW START POS:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x80, 0x00, 0x80), "SHOW TOWN:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW SELECTED TOWN:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW PAINT LINE:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW CLIMATE:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW FOREST:", false, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW TREE:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0x00, 0x80), "SHOW INFLULENCE:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW ARENA:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW PLANNED:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x42, 0x37, 0xff), "SHOW ARTIFACT:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0xff, 0x37), "SHOW DEBUG:", false, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW FOOTPATHS:", false, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0xff, 0x00), "SHOW SELECTED FOREST:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW FOOTBALL DEBUG:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0x19, 0x19, 0x19), "SHOW VILLAGER VISION:", false, false),
	ShowLine::ShowLineItem(LH3DColor(0x7d, 0x19, 0x7d), "SHOW SPELL DISPENSER:", true, false),
	ShowLine::ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW WORSHIP SITE POINTS:", false, false),
	ShowLine::ShowLineItem(LH3DColor(0x37, 0x37, 0x37), "Town Percent At Worship Site:", false, false),
};

static GatheringText* Font = GatheringText::gamefont[GAME_FONT_DEFAULT];

bool MapAreaSelection::Select(const MapCoords& pos, bool32_t confirm, bool32_t cancel)
{
	if (cancel)
	{
		HasStart = false;
		return false;
	}
	if (HasStart)
	{
		End = pos.GetLHPoint();
		if (confirm)
		{
			HasStart = false;
			return true;
		}
	}
	else if (confirm)
	{
		Start = pos.GetLHPoint();
		HasStart = true;
	}
	return false;
}

void MapAreaSelection::Draw()
{
	if (HasStart)
	{
		DrawBox(GetMin(), GetWidth(), GetDepth(), &Color);
	}
}

void MapAreaSelection::ForEachCell(bool32_t (*callback)(MapCoords* coords), float step)
{
	LHPoint min = GetMin();
	LHPoint max = GetMax();
	LHPoint point = min;
	point.y = 0.0f;
	for (; point.x < max.x; point.x += step)
	{
		for (point.z = min.z; point.z < max.z; point.z += step)
		{
			MapCoords coords(point);
			if (!callback(&coords))
			{
				return;
			}
		}
	}
}

LHPoint MapAreaSelection::GetMin() const
{
	LHPoint corner;
	corner.x = min(Start.x, End.x);
	corner.y = 0.0f;
	corner.z = min(Start.z, End.z);
	LH3DMapCoords coords(corner.x, corner.z);
	LH3DIsland::GetAltitude(coords);
	return corner;
}

LHPoint MapAreaSelection::GetMax() const
{
	LHPoint corner;
	corner.x = max(Start.x, End.x);
	corner.y = 0.0f;
	corner.z = max(Start.z, End.z);
	LH3DMapCoords coords(corner.x, corner.z);
	LH3DIsland::GetAltitude(coords);
	return corner;
}

LH3DMapCoords MapAreaSelection::GetMinMapCoords() const
{
	const LHPoint* corner = &GetMin();
	LH3DMapCoords  coords;
	coords.x = (LH3DMapCoordsFull)(corner->x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	coords.z = (LH3DMapCoordsFull)(corner->z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	coords.altitude = 0.0f;
	return coords;
}

LH3DMapCoords MapAreaSelection::GetMaxMapCoords() const
{
	const LHPoint* corner = &GetMax();
	LH3DMapCoords  coords;
	coords.x = (LH3DMapCoordsFull)(corner->x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	coords.z = (LH3DMapCoordsFull)(corner->z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	coords.altitude = 0.0f;
	return coords;
}

float MapAreaSelection::GetWidth() const
{
	return GetMax().x - GetMin().x;
}

float MapAreaSelection::GetDepth() const
{
	return GetMax().z - GetMin().z;
}

bool MapAreaSelection::Contains(const MapCoords& pos) const
{
	LHPoint min = GetMin();
	LHPoint max = GetMax();
	LHPoint point = pos.GetLHPoint();
	if (point.x >= min.x && point.x < max.x && point.z >= min.z && point.z < max.z)
	{
		return true;
	}
	return false;
}

inline ShowLine::ShowLineItem* ShowLine::GetItems()
{
	return Items;
}

void ShowLine::Line(SHOW_LINE type, const MapCoords& pos, float height)
{
	if (GetItems()[type].Enabled)
	{
		LHPoint from;
		LHPoint to;
		to = from = pos.GetLHPoint();
		from.y += height;
		LH3DLine::AddLine(from, to, &GetColor(type), NULL);
	}
}

void ShowLine::Line(SHOW_LINE type, const MapCoords& start, const MapCoords& end, float value, float height)
{
	if (GetItems()[type].Enabled)
	{
		Line(type, start, end, height);
		char text[100];
		sprintf(text, "%.2f", value);
		TextLine(type, end, text, SHOW_LINE_VALUE_TEXT_HEIGHT, NULL);
	}
}

void ShowLine::Line(SHOW_LINE type, const MapCoords& start, const MapCoords& end, float height)
{
	if (GetItems()[type].Enabled)
	{
		LHPoint from = start.GetLHPoint();
		LHPoint to = end.GetLHPoint();
		from.y += height;
		to.y += height;
		LH3DLine::AddLine(from, to, &GetColor(type), NULL);
	}
}

void ShowLine::Circle(SHOW_LINE type, const MapCoords& pos, float radius)
{
	if (GetItems()[type].Enabled)
	{
		pos.DrawCircle(radius, (uint32_t)(radius * SHOW_LINE_CIRCLE_SEGMENTS_PER_METRE), &GetColor(type),
		               SHOW_LINE_CIRCLE_HEIGHT);
	}
}

void ShowLine::TextLine(SHOW_LINE type, const MapCoords& pos, char* text, float height, LH3DColor* color)
{
	if (GetItems()[type].Enabled && Font)
	{
		LHPoint point = pos.GetLHPoint();
		point.y += height;
		int   x;
		int   y;
		float depth;
		if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) == LH3D_PROJECT_ON_SCREEN)
		{
			LHPoint top((float)x, (float)y, depth);
			LHPoint bottom = top;
			bottom.y = top.y - height;
			if (!color)
			{
				color = &GetColor(type);
			}
			LH3DColor text_color = *color;
			LH3DLine::AddLine(top, bottom, &text_color, NULL);
			float    size = (float)LHSys::TheSystem.screen.height * SHOW_LINE_TEXT_SIZE_SCREEN_FRACTION;
			float    width = Font->GetStringWidth(text, strlen(text), size);
			LHRegion region;
			region.Set(x, y, (long)width, (long)size);
			LH3DColor box_color(SHOW_LINE_COLOUR_CHANNEL_MAX - text_color.r,
			                    SHOW_LINE_COLOUR_CHANNEL_MAX - text_color.g,
			                    SHOW_LINE_COLOUR_CHANNEL_MAX - text_color.b);
			EditorIconBase::DrawBox(&region, &box_color, SHOW_LINE_COLOUR_CHANNEL_MAX, 0);
			Font->DrawTextRaw(CHAR2WCHAR(text), strlen(text), (float)x, (float)y, depth, size, &text_color, false, NULL,
			                  0.0f, SHOW_LINE_TEXT_CLIP_BOTTOM);
		}
	}
}

void ShowLine::Cell(SHOW_LINE type, const MapCoords& pos)
{
	if (GetItems()[type].Enabled)
	{
		pos.ShowMapCell(&GetColor(type));
	}
}

void ShowLine::LineFromHand(SHOW_LINE type, const MapCoords& pos)
{
	if (GetItems()[type].Enabled)
	{
		LHPoint hand = GGame::g_game->MyInterface()->status->ReportedHandPos;
		LHPoint to = pos.GetLHPoint();
		to.y += SHOW_LINE_HAND_LINE_HEIGHT;
		LH3DLine::AddLine(hand, to, &GetColor(type), NULL);
	}
}

LH3DColor ShowLine::GetColor(SHOW_LINE type)
{
	if (GetItems()[type].Flash &&
	    GGame::g_game->data.RealGameTurn % SHOW_LINE_FLASH_PERIOD > SHOW_LINE_FLASH_LAST_OFF_TURN)
	{
		LH3DColor color;
		color.Set(SHOW_LINE_COLOUR_CHANNEL_MAX, SHOW_LINE_COLOUR_CHANNEL_MAX - GetItems()[type].Color.GetR(),
		          SHOW_LINE_COLOUR_CHANNEL_MAX - GetItems()[type].Color.GetG(),
		          SHOW_LINE_COLOUR_CHANNEL_MAX - GetItems()[type].Color.GetB());
		return color;
	}
	return GetItems()[type].Color;
}
