#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h>
#include <Lionhead/LH3DLib/development/LH3DMenu.h> /* For BMan_Check */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint, struct Point2D */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>

#include "Game.h"
#include "Landscape.h"
#include "LandscapeConstants.h" /* For LandscapeExtent */
#include "MobileWallHug.h"
#include "Villager.h"
#include "VillagerInfo.h"

#include "EditorHug.h"

// BW1W120 0060c180 BW1M119 null
void MapCoordsToPoint2D(Point2D& point, const MapCoords& coords);

std::map<MapCoords, int> EditorHug::DebugCells;

EditorHug* EditorHug::Create(Prss* parent)
{
	EditorHug* editorHug = NEW(23) EditorHug;
	editorHug->NumMoving = editorHug->NumFootpath = 0;
	for (Living* living = GGame::g_game->GameLists.LivingList.head; living != NULL; living = living->next)
	{
		Villager* villager = dynamic_cast<Villager*>(living);
		if (villager != NULL && (villager->action.GetState(LIVING_ACTION_INDEX_TOP) == VILLAGER_STATE_MOVE_TO_POS ||
		                         villager->action.GetState(LIVING_ACTION_INDEX_TOP) == VILLAGER_STATE_MOVE_ON_PATH))
		{
			editorHug->NumMoving++;
			if (villager->GetMoveState() == MOVE_TO_STATES_STEP_THROUGH)
			{
				editorHug->NumFootpath++;
			}
		}
	}
	editorHug->Parent = parent;
	editorHug->Sub = NULL;
	editorHug->Active = true;
	setfocus(editorHug);
	return editorHug;
}

Prss* EditorHug::ProcessTurn()
{
	if (!Active)
	{
		delete this;
		return NULL;
	}
	ProcessSubProcess();
	return this;
}

void EditorHug::Display()
{
	if (Sub == NULL)
	{
		LH3DVideo::Col yellow = {0xff, 0xff, 0, 0};
		LH3DVideo::Col black = {0, 0, 0, 0};
		Fonts[FONT_SIZE_MEDIUM].Mess(LHSPrintf("Of %d moving, %d footpath", NumMoving, NumFootpath), 0, 0, &yellow,
		                             &black, FONT_NO_CURSOR);
		for (std::map<MapCoords, int>::iterator cell = DebugCells.begin(); cell != DebugCells.end(); cell++)
		{
			Point2D point;
			MapCoordsToPoint2D(point, cell->first);
		}
		Point2D last;
		MapCoordsToPoint2D(last, *Path.begin());
		for (std::list<MapCoords>::iterator step = Path.begin(); step != Path.end(); ++step)
		{
			Point2D point;
			MapCoordsToPoint2D(point, *step);
			last = point;
		}
		if (Path.end() != Path.begin())
		{
			LHPoint bottom;
			LHPoint top;
			GLandscape::ConvertMapCoordToLandscapePoint(*--Path.end(), bottom);
			top = bottom;
			top.y = bottom.y + EDITOR_HUG_MARKER_HEIGHT;
			LH3DColor white(0xff, 0xff, 0xff, 0xff);
			LH3DLine::AddLine(bottom, top, &white, &white);
		}
	}
	else
	{
		DisplaySubProcess();
	}
}

void EditorHug::PrssMouse(MouseInput* input)
{
	if (input->Button == 0)
	{
		return;
	}
	if (BMan_Check(this, input->Pos.x, input->Pos.y, input->Button))
	{
		return;
	}
	LHCoord mouse = LHSys::TheSystem.mouse.Pos();
	Point2D pos;
	if (!LH3DIsland::RayCastFrom2DPoint(mouse, &pos.x, &pos.y, false, 0.0f))
	{
		return;
	}
	if (input->Button == 1)
	{
		LHPoint point(pos.x, 0.0f, pos.y);
		GLandscape::ConvertLandscapePointToMapCoord(point, Start);
		return;
	}
	LHPoint point(pos.x, 0.0f, pos.y);
	GLandscape::ConvertLandscapePointToMapCoord(point, Goal);
	Path.clear();
	Villager* villager = Villager::Create(Start, GVillagerInfo::InfoList, 21, false);
	villager->circle_hug_info.SetObjectPtr(NULL, NULL, false);
	villager->SetupMobileMoveToPos(Goal, MOVE_TO_STATES_LINEAR);
	villager->speed = EDITOR_HUG_VILLAGER_SPEED;
	Path.push_back(villager->Pos);
	int count = EDITOR_HUG_MAX_STEPS;
	while (villager->MoveTo() != MOVE_TO_STATES_REACHED_DESTINATION && count-- > 0)
	{
		Path.push_back(villager->Pos);
		DoWallHuggerLookahead();
	}
	Path.push_back(villager->Pos);
	villager->ToBeDeleted(false);
}

void EditorHug::ClickFunction(int id, int button, int data) {}
