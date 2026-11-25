#include "Debug.h"

#include <stdio.h>   /* For vsprintf */
#include <windows.h> /* For LHSystem.h's HINSTANCE, LRESULT */

#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHTimer.inl> /* For LHTimer */
#include <chlasm/Enum.h>                     /* For OBJECT_TYPE_LAST */

#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "CreatureAttitudeConstants.h"
#include "Abode.h"
#include "Animal.h"
#include "CellBox.h"
#include "Game.h"
#include "Landscape.h" /* For GLandscape */
#include "Player.h"
#include "Pot.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"
#include "WorshipSite.h"
#include "WorshipTotem.h"

static const float GDebugInitialTimeSinceSpeedChange = 1000.0f;

static float unused = 0.0f;

const char GDebug::ObjectTypeNames[OBJECT_TYPE_LAST][64] = {
	"Abode",           //
	"Creature",        //
	"Villager",        //
	"Magic",           //
	"Animal",          //
	"Lightning",       //
	"ForestTree",      //
	"FirewallSection", //
	"CitadelPart",     //
	"Terrain",         //
	"MagicLiving",     //
	"Wall",            //
	"FakeWall",        //
	"SpellSeed",       //
	"Boundry",         //
	"Ball",            //
	"Shot",            //
	"ComputerPlayer",  //
	"Field",           //
	"Feature",         //
	"MobileObject",    //
	"Pot",             //
	"Football",        //
	"Ground",          //
	"Prayer",          //
	"ShowNeed",        //
	"Dummy",           //
};

const char GDebug::AnimalTypeNames[ANIMAL_INFO_LAST][64] = {
	"Cow",       //
	"Crow",      //
	"Dove",      //
	"Lion",      //
	"Horse",     //
	"Vulture",   //
	"Bear",      //
	"Pig",       //
	"Elephant",  //
	"Eagle",     //
	"Wolf",      //
	"Sheep",     //
	"Crocodile", //
	"Apes",      //
	"Chicken",   //
};

GDebug::GDebug()
{
	field_0x0.Start();
	field_0x2d294 = 1;
	field_0x13c = 1;
	field_0x12c = 0;
	ShowVillagerDebugText = false;
	field_0x124 = 0;
	field_0x120 = 0;
	ShowReactions = false;
	field_0x118 = 0;
	field_0x128 = 0;
	field_0x130 = 0;
	ShowHowImpressed = false;
	field_0x2d29c = false;
	field_0x138 = 0;
	DebugDrawMode = 0;
	field_0x2d28c = 0;
	ShowIndirectFeedbackLessons = false;
	ShowCreatureStatistics = false;
	field_0x2d298 = 0;
	LogRand = false;
	LogAllocations = false;
	LogCollide = false;
	LogCreatures = false;
	LogTownDesire = false;
	LogVillagers = false;
	for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
	{
		CategoryEnabled[category] = false;
	}
	TimeSinceSpeedChange = (int)GDebugInitialTimeSinceSpeedChange;
	field_0x2d288 = 0;
}

GDebug::~GDebug() {}

void GDebug::SetMessage(char* fmt, ...)
{
	if (CategoryEnabled[0])
	{
		va_list args;
		va_start(args, fmt);
		AddMessage(0, fmt, args);
	}
}

void GDebug::SetMessage(uint16_t category, char* fmt, ...)
{
	if (CategoryEnabled[category])
	{
		va_list args;
		va_start(args, fmt);
		AddMessage(category, fmt, args);
	}
}

void GDebug::AddMessage(uint16_t category, char* fmt, va_list args)
{
	int slot = -1;
	for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
	{
		if (Messages[category][i][0] == '\0')
		{
			slot = i;
			break;
		}
	}
	if (slot >= 0)
	{
		vsprintf(Messages[category][slot], fmt, args);
	}
}

void GDebug::DrawMessages(long x, long y)
{
	int locked = LHSys::GetScreen().isLocked;
	int wasLocked = locked;
	for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
	{
		char* message = Messages[GDEBUG_FIRST_DRAWN_CATEGORY][i];
		if (message[0] != '\0')
		{
			if (!locked)
			{
				if (LHSys::GetScreen().Lock(0))
				{
					continue;
				}
				locked = true;
			}
			LHSys::GetText().Draw(x, y, message, 1);
			y += LHSys::GetText().LineHeight;
		}
	}
	for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
	{
		if (CategoryEnabled[category] && category != GDEBUG_FIRST_DRAWN_CATEGORY)
		{
			for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
			{
				char* message = Messages[category][i];
				if (message[0] != '\0')
				{
					if (!locked)
					{
						if (LHSys::GetScreen().Lock(0))
						{
							continue;
						}
						locked = true;
					}
					LHSys::GetText().Draw(x, y, message, 1);
					y += LHSys::GetText().LineHeight;
				}
			}
		}
	}
	if (locked && !wasLocked)
	{
		LHSys::GetScreen().Unlock();
	}
}

void GDebug::ClearMessages(long index)
{
	if (index == -1)
	{
		for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
		{
			for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
			{
				Messages[category][i][0] = '\0';
			}
		}
	}
	else if (index < GDEBUG_MESSAGES_PER_CATEGORY)
	{
		Messages[0][index][0] = '\0';
	}
}

const char* GDebug::GetObjectTypeDebugString(Object* object)
{
	static char debugText[256];
	const char* text = "";
	if (object == NULL)
	{
		return "NULL OBJECT";
	}
	switch (object->info->type)
	{
	case OBJECT_TYPE_ABODE:
		((Abode*)object)->DebugText(0);
		break;
	case OBJECT_TYPE_ANIMAL:
		((Animal*)object)->DebugText(false);
		text = "";
		break;
	case OBJECT_TYPE_CREATURE:
		text = "OBJECT_TYPE_CREATURE";
		break;
	case OBJECT_TYPE_MAGIC:
		text = "OBJECT_TYPE_MAGIC";
		break;
	case OBJECT_TYPE_LIGHTNING:
		text = "OBJECT_TYPE_LIGHTNING";
		break;
	case OBJECT_TYPE_FOREST_TREE:
		text = "OBJECT_TYPE_FOREST_TREE";
		break;
	case OBJECT_TYPE_FIREWALL_SECTION:
		text = "OBJECT_TYPE_FIREWALL_SECTION";
		break;
	case OBJECT_TYPE_TERRAIN:
		text = "OBJECT_TYPE_TERRAIN";
		break;
	case OBJECT_TYPE_MAGIC_LIVING:
		text = "OBJECT_TYPE_MAGIC_LIVING";
		break;
	case OBJECT_TYPE_WALL_SECTION:
		text = "OBJECT_TYPE_WALL_SECTION";
		break;
	case OBJECT_TYPE_FAKE_WALL_SECTION:
		text = "OBJECT_TYPE_FAKE_WALL_SECTION";
		break;
	case OBJECT_TYPE_SPELL:
		text = "OBJECT_TYPE_SPELL";
		break;
	case OBJECT_TYPE_BOUNDRY:
		text = "OBJECT_TYPE_BOUNDRY";
		break;
	case OBJECT_TYPE_BALL:
		text = "OBJECT_TYPE_BALL";
		break;
	case OBJECT_TYPE_CITADEL: {
		WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
		if (totem != NULL)
		{
			totem->Site->UpdateDebugText(false);
			text = debugText;
		}
		break;
	}
	case OBJECT_TYPE_VILLAGER:
		((Villager*)object)->DebugText(false);
		text = debugText;
		break;
	case OBJECT_TYPE_POT:
		((Pot*)object)->DebugText(0);
		text = debugText;
		break;
	default:
		text = "UNKNOWN OBJECT";
		break;
	}
	return text;
}

void GDebug::UpdatePlayerScores(uint16_t update_period)
{
	if (GGame::g_game->data.GameTurn % update_period != 0)
	{
		for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
		     player = GGame::g_game->GetNextPlayer(player))
		{
			uint32_t playerNumber = player->GetPlayerNumber();
			PlayerScores[playerNumber].Score = 0;
			PlayerScores[playerNumber].PlayerNumber = playerNumber;
			for (Town* town = player->towns.head; town != NULL; town = town->next)
			{
				PlayerScores[playerNumber].Score += town->GetPopulation();
			}
		}
		qsort(PlayerScores, (uint16_t)GGame::g_game->GetNoPlayers(), sizeof(PlayerScores[0]),
		      GUtils::CompareDescending);
	}
	for (uint32_t i = 0; i < GGame::g_game->GetNoPlayers(); i++)
	{
		if (PlayerScores[i].PlayerNumber == GGame::g_game->PlayerIndex)
		{
			SetMessage("%d. %s	%d **** YOU ****", i, GGame::g_game->GetPlayer(PlayerScores[i].PlayerNumber)->name,
			           PlayerScores[i].Score);
		}
		else
		{
			SetMessage("%d. %s	%d", i, GGame::g_game->GetPlayer(PlayerScores[i].PlayerNumber)->name,
			           PlayerScores[i].Score);
		}
	}
}

void GDebug::Update() {}

uint8_t                CellBox::NextShade;
LHLinkedList<CellBox*> CellBox::Boxes;

void CellBox::DrawAll()
{
	for (CellBox* box = NULL; (box = Boxes.FindNext(box)) != NULL;)
	{
		switch (box->Type)
		{
		case CELL_BOX_TYPE_BOX:
			box->DrawBox();
			break;
		case CELL_BOX_TYPE_CIRCLE:
			box->DrawCircle();
			break;
		}
	}
}

CellBox::CellBox(const MapCoords& pos)
{
	GLandscape::ConvertMapCoordToLandscapePoint(pos, Min);
	Max = Min;
	Max.y += CELL_BOX_HEIGHT;
	Type = CELL_BOX_TYPE_BOX;
	Colour.Set(0xff, 0, NextShade, NextShade);
	NextShade += CELL_BOX_SHADE_STEP;
	for (CellBox* box = NULL; (box = Boxes.FindNext(box)) != NULL;)
	{
		if (Min == box->Min && Max == box->Max)
		{
			delete this;
			return;
		}
	}
	Boxes.Add(this);
}

CellBox::CellBox(const MapCoords& pos, const LH3DColor& colour)
{
	GLandscape::ConvertMapCoordToLandscapePoint(pos, Min);
	Max = Min;
	Max.y += CELL_BOX_HEIGHT;
	Type = CELL_BOX_TYPE_BOX;
	Colour = colour;
	for (CellBox* box = NULL; (box = Boxes.FindNext(box)) != NULL;)
	{
		if (Min == box->Min && Max == box->Max)
		{
			delete this;
			return;
		}
	}
	Boxes.Add(this);
}

CellBox::CellBox(const MapCoords& pos, float radius)
{
	Pos = pos;
	Radius = radius;
	Type = CELL_BOX_TYPE_CIRCLE;
	Colour.Set(0xff, 0, NextShade, NextShade);
	CellBox* box = NULL;
	NextShade += CELL_BOX_SHADE_STEP;
	while ((box = Boxes.FindNext(box)) != NULL)
	{
		if (pos == box->Pos && Radius == radius)
		{
			delete this;
			return;
		}
	}
	Boxes.Add(this);
}

void CellBox::DrawBox() {}

void CellBox::DrawCircle()
{
	Pos.DrawCircle(Radius, (unsigned long)max(Radius * Radius, CELL_BOX_CIRCLE_MIN_SEGMENTS), &Colour,
	               CELL_BOX_CIRCLE_HEIGHT);
}

void GDebug::CycleDebugDrawMode()
{
	DebugDrawMode = (uint8_t)(DebugDrawMode + 1) % GDEBUG_NUM_DEBUG_DRAW_MODES;
	CategoryEnabled[GDEBUG_DEBUG_DRAW_CATEGORY] = DebugDrawMode != 0;
}
