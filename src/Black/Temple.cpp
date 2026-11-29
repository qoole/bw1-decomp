#include "Temple.h"

float    Temple::DoorPosition;
int      Temple::FadeCount;
uint32_t Temple::FadeColour;
float    Temple::FadeTarget;
int      Temple::LeaveCitadel;

#include <math.h>    /* For fabs, sin */
#include <windows.h> /* For GetTickCount */

#include <Lionhead/LH3DLib/development/LH3DFade.h>      /* For class LH3DFade */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h> /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DTech.h>      /* For struct LH3DTech */

#include "Audio.h"           /* For class GAudio */
#include "ChallengeRoom.h"   /* For class ChallengeRoom, struct SnapShotData */
#include "ColourConstants.h" /* For White */
#include "CreatureRoom.h"    /* For class CreatureRoom */
#include "CreditsRoom.h"     /* For class CreditsRoom */
#include "DialogBoxBase.h"   /* For class DialogBoxBase */
#include "Game.h"            /* For class GGame */
#include "GameOptionsRoom.h" /* For class GameOptionsRoom */
#include "Global.h"          /* For struct GGlobal */
#include "HelpSystem.h"      /* For class HelpSystem */
#include "ControlMap.h"      /* For struct ControlMap */
#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "ZeroPointConstants.h"
#include "Citadel.h"
#include "CitadelPeople.h" /* For class CPController */
#include "InnerCamera.h"
#include "LandAlignement.h" /* For class GLandAlignement */ /* For struct InnerCamera */
#include "Interface.h"                                      /* For struct GInterface */
#include "LoadingScreen.h"                                  /* For RenderLoadingFrame */
#include "SaveGameRoom.h"                                   /* For class SaveGameRoom */
#include "Script.h"                                         /* For class GScript */
#include "UniverseRoom.h"                                   /* For class UniverseRoom */
#include "WorldRoom.h"                                      /* For class WorldRoom */
#include "alexmfc.h"                                        /* For struct SetupBox */

float     Temple::FadeLevel = 1.0f;
LH3DColor Temple::CitadelColour(0xffffffff);
LH3DColor Temple::CitadelSpecular(0);
bool      Temple::MultiplayerCitadel;

static int RoomDoors[TEMPLE_ROOM_COUNT] = {-1, 5, 7, 13, 3, 9, 11};

Temple::Temple()
{
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_WORLD] = NEW(52) WorldRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREATURE] = NEW(54) CreatureRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CHALLENGE] = NEW(56) ChallengeRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_UNIVERSE] = NEW(58) UniverseRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_GAME_OPTIONS] = NEW(60) GameOptionsRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_SAVE_GAME] = NEW(62) SaveGameRoom();
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREDITS] = NEW(64) CreditsRoom();
	RenderLoadingFrame(true);
	ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	SelectedRoom = NULL;
	EngineInitialised = false;
	field_0x50 = 0;
}

Temple::~Temple()
{
	CloseEngine();
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		delete rooms[i];
	}
}

void Temple::InitEngine(TempleRoomsEnum room, int start_in_room, int unused)
{
	HelpSuppressed = 0;
	LeaveCitadel = 0;
	if (!EngineInitialised)
	{
		EngineInitialised = true;
		fov = LH3DTech::g_camera.fov;
		FadeLevel = 1.2f;
		FadeTarget = 0.0f;
		TempleRoom::InitCommon();
		if (start_in_room)
		{
			ActiveRoom = rooms[room];
		}
		if (!ActiveRoom)
		{
			ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
		}
		if (SelectedRoom)
		{
			SelectedRoom->InitEngine();
		}
		if (ActiveRoom)
		{
			ActiveRoom->OnEnterRoom();
			ActiveRoom->InitEngine();
			ActiveRoom->TriggerIntroCamera(false, NULL, NULL);
		}
		rooms[TEMPLE_ROOM_WORLD]->InitEngine();
	}
}

void Temple::CloseEngine()
{
	if (EngineInitialised)
	{
		EngineInitialised = false;
		LH3DTech::ChangeFov(fov);
		FadeTarget = 0.0f;
		for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
		{
			rooms[i]->CloseEngine();
		}
		TempleRoom::DestroyCommon();
		GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_FIRE_01, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
		GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_WATERFLOW, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
		FadeLevel = 1.0f;
		FadeTarget = 0.0f;
		FadeColour = 0xffffffff;
		FadeCount = 0;
	}
}

void Temple::UpdateFade()
{
	if (FadeLevel >= FadeTarget)
	{
		FadeLevel = FadeLevel - (int)LH3DTech::g_delta_time * 0.001f;
		if (FadeLevel < FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			if (FadeTarget <= 0.0f)
			{
				FadeColour = 0;
			}
		}
	}
	else
	{
		FadeLevel = FadeLevel + (int)LH3DTech::g_delta_time * 0.001f;
		if (FadeLevel > FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			FadeTarget = 0.0f;
		}
	}
	int           alpha = FadeLevel > 1.0f ? 255 : (int)(FadeLevel * 255.0f);
	unsigned long packed = (FadeColour & LH3D_COLOR_RGB_MASK) + (alpha << 24);
	LH3DFade::SetColor(packed);
}

void Temple::SetSelectedRoom(TempleRoomsEnum room)
{
	if (room >= TEMPLE_ROOM_COUNT)
	{
		SelectedRoom = NULL;
	}
	else
	{
		SelectedRoom = rooms[room];
	}
	if (SelectedRoom == ActiveRoom)
	{
		SelectedRoom = NULL;
	}
}

bool32_t Temple::ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	if (ActiveRoom)
	{
		if (GGame::g_game->help_system)
		{
			GInterface* game_interface = GGame::g_game->MyInterface();
			GGame::g_game->help_system->ProcessInterface(&game_interface->LocalScreenCursorXY,
			                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
			                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
		}
		return ActiveRoom->UpdateMouse(coord, message);
	}
	return false;
}

bool32_t Temple::DoAction(BINDABLE_ACTIONS action)
{
	if (!GGame::g_game->GameOverStarted)
	{
		switch (action)
		{
		case BINDABLE_ACTION_ZOOM_TO_INSIDE_TEMPLE:
			if (GoToRoom(TEMPLE_ROOM_WORLD))
			{
				return true;
			}
			break;
		case BINDABLE_ACTION_ZOOM_TO_CREATURE_ROOM:
			if (GoToRoom(TEMPLE_ROOM_CREATURE))
			{
				return true;
			}
			break;
		case BINDABLE_ACTION_ZOOM_TO_CHALLENGE_ROOM:
			if (GoToRoom(TEMPLE_ROOM_CHALLENGE))
			{
				return true;
			}
			break;
		case BINDABLE_ACTION_ZOOM_TO_SAVE_GAME_ROOM:
			if (GoToRoom(TEMPLE_ROOM_SAVE_GAME))
			{
				return true;
			}
			break;
		case BINDABLE_ACTION_ZOOM_TO_OPTIONS_ROOM:
			if (GoToRoom(TEMPLE_ROOM_GAME_OPTIONS))
			{
				return true;
			}
			break;
		case BINDABLE_ACTION_ZOOM_TO_LIBRARY:
			if (GoToRoom(TEMPLE_ROOM_CREDITS))
			{
				return true;
			}
			break;
		}
	}
	return false;
}

void Temple::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture)
{
	((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->UpdateChallenge(data, count, values, types, take_picture);
}

unsigned long Temple::GetNumberOfChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfChallenges();
}

unsigned long Temple::GetNumberOfCompletedChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfCompletedChallenges();
}

void Temple::SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll)
{
	ActiveRoom->SetCameraToLookAtSubMesh(sub_mesh, pitch, yaw, roll);
}

void Temple::CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align)
{
	if (ActiveRoom)
	{
		ActiveRoom->CalculateTooltipsInsideCitadel(action, text, align);
	}
}

bool Temple::StartScript(unsigned long challenge_id)
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->StartScript(challenge_id);
}

void Temple::ProcessGameTurn()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		GGlobal::Global.debug.ClearMessages(-1);
		GScript::g_scriptDLL->LookIn(VMScriptType_RunWhilePaused);
		GGlobal::Global.audio->ProcessAudioGameTurn();
		if (GGame::g_game->help_system)
		{
			GGame::g_game->help_system->Process();
		}
	}
}

void Temple::StartTempleScript(char* script_name)
{
	if (!GGame::g_game->IsMultiplayerGame() && !GGame::g_game->SkirmishGame)
	{
		GGame::g_game->script->StartScript(script_name);
	}
}
