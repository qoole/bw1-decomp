#include "Config.h"

#include <cstdio> /* For sprintf */
#include <ctime>  /* For asctime, localtime, time */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For LH3DLevelOfDetail::g_detail_idx */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender::g_frame */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For LH3DTech::g_timer, g_b_grosse_merde */
#include <Lionhead/LHLib/ver5.0/LHTimer.h>                  /* For struct LHTimer */

static int   FPSSampleTime = -1;
static int   FPSSampleFrame = -1;
static float FPSSample;

#include "MapCoordsMeters.h" /* For MapCoords::MetersX, MapCoords::MetersZ */
#include "GameTimeConstants.h"
#include "Camera.h"
#include "CameraModeNew3.h"  /* For class CameraModeNew3 */
#include "ColourConstants.h" /* For White */
#include "CPUCheck.h"        /* For class CPUCheck */
#include "Creature.h"
#include "CreatureInfo.h"
#include "CreaturePhysical.h"
#include "Game.h"
#include "CellSize.h"
#include "Script.h"

static LHReleasedOSFile ConfigFile;

void Config::Init()
{
	time_t now;
	char   text[5000];

	time(&now);
	char* timeText = asctime(localtime(&now));

	sprintf(text, "Config%d.txt", LH3DLevelOfDetail::g_detail_idx);
	if (file.Open(text, LH_FILE_NEW) == LH_FILE_RESULT_OK)
	{
		CPUCheck cpu;
		cpu.CreateStrings();
		char* summary = cpu.Summary;
		sprintf(text, "%s: Detail:%d\n", timeText, LH3DLevelOfDetail::g_detail_idx);
		if (summary != NULL)
		{
			strcat(text, summary);
		}
		else
		{
			strcat(text, "\nWindows/DDraw stuff not available");
		}
		file.Write(text);
	}

	CameraMode = NEW(42) CameraModeNew3(GGame::g_game->GetCamera());
}

void ConfigSetCamera(int game_turn)
{
	g_b_grosse_merde = GROSSE_MERDE_POSITION_AND_FOCUS;
	if (game_turn < 200)
	{
		grosse_merde_pos.Set(1942.0f, 141.0f, 2377.0f);
		grosse_merde_foc.Set(1993.0f, 118.0f, 2387.0f);
	}
}

int ConfigGetFPS()
{
	if (FPSSampleTime == -1)
	{
		FPSSampleTime = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
		                      (float)(uint32_t)LH3DTech::g_timer.ElapsedTime);
		FPSSampleFrame = LH3DRender::g_frame;
		return 0;
	}

	int elapsed = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
	                    (float)(uint32_t)LH3DTech::g_timer.ElapsedTime) -
	              FPSSampleTime;
	if (elapsed < 1000)
	{
		return (int)FPSSample;
	}

	float fps = (float)(LH3DRender::g_frame - FPSSampleFrame) * 1000.0f / elapsed;
	FPSSampleTime = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
	                      (float)(uint32_t)LH3DTech::g_timer.ElapsedTime);
	FPSSampleFrame = LH3DRender::g_frame;
	FPSSample = fps;
	return (int)fps;
}

void Config::Process()
{
	char text[1000];

	int fps = ConfigGetFPS();

	if (fps != LastFPS)
	{
		sprintf(text, "GT:%d, FPS:%d, Obj:%d ", GGame::g_game->data.GameTurn, fps, GGame::g_game->TotalObjects);
		file.Write(text);
		GCamera* camera = GGame::g_game->GetCamera();
		sprintf(text, "%s\n", camera->GetDebugText());
		file.Write(text);
		LastFPS = fps;
	}

	ProcessOneGameTurn();
}

void Config::ProcessOneGameTurn()
{
	static LHPoint cameraOrigin(1942.0f, 141.0f, 2377.0f);
	static LHPoint cameraHeading(1993.0f, 118.0f, 2387.0f);

	uint32_t gameTurn = GGame::g_game->data.GameTurn;
	LHPoint  pos(2193.0f, 0.0f, 2359.0f);
	pos.y = LH3DIsland::GetAltitude(pos);

	GGame::g_game->GetCamera()->CameraOriginZoomer.SetPosition(cameraOrigin);
	GGame::g_game->GetCamera()->CameraHeadingZoomer.SetPosition(cameraHeading);

	switch (gameTurn)
	{
	case 300: {
		MapCoords coords(pos);
		Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
		if (creature == NULL)
		{
			creature = Creature::Create(coords, CreatureInfo::Infos, GGame::g_game->MyPlayer());
		}
		creature->ForceMoveMapObjectWithoutWalking(coords);
		creature->MoveToDevelopmentPhase(DEVELOPMENT_PHASE_FULLY_MATURE, 0);
		creature->ConfinementRadius = 0.0f;
		GGame::g_game->SetPacket((PACKET_TYPE)0x51, creature->GetIndexOffset(),
		                         creature->physical->Creature3d->GetSize() + 1.5f);
		GGame::g_game->script->Reset(true);
		Record("Create Creature", coords);
		break;
	}
	case 200: {
		MapCoords coords(pos);
		GScript::CastSpellAtPos(coords, MAGIC_TYPE_SHIELD, coords, NULL, false, 45.0f, 10.0f, 0.0f,
		                        LHPoint(0.0f, 0.0f, 0.0f));
		Record("Cast Shied", coords);
		break;
	}
	case 600:
		cameraOrigin.x = pos.x + 50.0f;
		cameraHeading = pos;
		cameraOrigin.y = pos.y + 50.0f;
		cameraOrigin.z = pos.z + 50.0f;
		Record("Create Creature", cameraOrigin);
		break;
	case 1200:
		GGame::g_game->GameMode = GAME_MODE_QUITTING;
		Record("Quit:");
		break;
	}
}

void Config::Record(char* text)
{
	char line[250];

	sprintf(line, "%s@%d\n", text, GGame::g_game->data.GameTurn);
	file.Write(line);
}

void Config::Record(char* text, MapCoords& coords)
{
	char line[250];

	sprintf(line, "%s[%.2f,%.2f]@%d\n", text, coords.MetersX(), coords.MetersZ(), GGame::g_game->data.GameTurn);
	file.Write(line);
}

void Config::Record(char* text, LHPoint& point)
{
	char line[250];

	sprintf(line, "%s[%.2f,%.2f,%.2f]@%d\n", text, point.x, point.y, point.z, GGame::g_game->data.GameTurn);
	file.Write(line);
}

LH_FILE_RESULT LHOSFile::Write(const char* str)
{
	return Write(str, strlen(str), NULL);
}

void Config::CloseDown()
{
	ConfigFile.Close();
}

static float unused;
