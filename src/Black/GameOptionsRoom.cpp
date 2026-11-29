#include "GameOptionsRoom.h"

#include <string.h> /* For strcpy */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>        /* For class LHSession */

#include "alexmfc.h"          /* For struct SetupBox */
#include "ColourConstants.h"  /* For White */
#include "DialogBoxOptions.h" /* For class DialogBoxOptions */
#include "FrontEnd.h"         /* For struct FrontEnd */
#include "Game.h"             /* For class GGame */
#include "GameTimeConstants.h"
#include "InnerCamera.h"          /* For struct InnerCamera */
#include "MiniDialogBoxOptions.h" /* For class MiniDialogBoxOptions */
#include "ProfileEditor.h"        /* For class ProfileEditor */
#include "Temple.h"               /* For struct Temple */
#include "WorldRoom.h"            /* For class WorldRoom */

GameOptionsRoom::GameOptionsRoom() : PictureRoomBase("Game Options Room")
{
	RoomPosition = LHPoint(87.0f, 0.0f, 87.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\optionslo.l3d"
	                                                      : "data\\citadel\\engine\\options.l3d";
	LightsName = "data\\citadel\\engine\\options.glw";
	CameraName = "data\\citadel\\engine\\options.cam";
	DomeMeshName = "data\\citadel\\engine\\optionsdome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\optionsfloorlo.l3d"
	                                                           : "data\\citadel\\engine\\optionsfloor.l3d";
	ExtraMeshName = NULL;
	RoomType = 1;
	CameraZoomMax = 30.0f;
	strcpy(HelpScriptName, "CitadelWorldRoomHelp");
	CameraPoints[0].Set(0.0f, -7.0f, 20.0f);
	CameraPoints[2].Set(0.0f, 6.0f, -4.0f);
	CameraPoints[1].Set(0.0f, 7.0f, 20.0f);
	CameraPoints[3].Set(0.0f, -6.0f, -4.0f);
	LeaveRoom = false;
}

void GameOptionsRoom::MakeScrollText(LH3DTexture* texture) {}

void GameOptionsRoom::InitEngine()
{
	PictureRoomBase::InitEngine();
	LeaveRoom = false;
}

GameOptionsRoom::~GameOptionsRoom() {}

void GameOptionsRoom::Draw()
{
	PictureRoomBase::Draw();
}

bool32_t GameOptionsRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return PictureRoomBase::UpdateMouse(coord, message);
}

uint32_t GameOptionsRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return PictureRoomBase::UpdateKeyboard(key, modifiers);
}

void GameOptionsRoom::Update()
{
	if (SetupBox::GetCurrentActiveBox() == NULL && camera->State == 1)
	{
		if (!LeaveRoom && GGame::g_game->temple->ActiveRoom == this)
		{
			FrontEnd::SetCursorOn();
			GGame::g_game->dialog_box_options->mini->Show();
			LeaveRoom = true;
		}
		else if (!ProfileEditor::RestartRequired)
		{
			FrontEnd::SetCursorOff();
			GGame::g_game->temple->GoToRoom(TEMPLE_ROOM_WORLD);
			LeaveRoom = false;
		}
	}
}

bool32_t GameOptionsRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		return true;
	}
	if (GGame::g_game->network.session->Players.count == 1 && WorldRoom::RoomsAvailable)
	{
		return true;
	}
	return false;
}
