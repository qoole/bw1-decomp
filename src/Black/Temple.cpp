#include "Temple.h"

float    Temple::DoorPosition;
int      Temple::FadeCount;
uint32_t Temple::FadeColour;
float    Temple::FadeTarget;
int      Temple::LeaveCitadel;

static float unused_a[2];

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

// BW1W120 00bec284
extern TempleRoomsEnum CurrentRoom;
// BW1W120 00e36118
extern int TempleSelectedControl;
// BW1W120 00e3610c
extern int TempleMoveButtonHeld;
// BW1W120 00e36110
extern int TempleApplyButtonHeld;
// BW1W120 00e360d8
extern LHPoint TempleHandDirection;
// BW1W120 00e360c8
extern LHPoint TempleHandPos;
// BW1W120 00e360b8
extern LHPoint TempleHandUp;
// BW1W120 00e3611c
extern bool TempleHandVisible;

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

bool32_t Temple::GoToRoom(TempleRoomsEnum room)
{
	if (CurrentRoom != TEMPLE_ROOM_COUNT && room != CurrentRoom)
	{
		LeaveCitadel = 1;
	}
	if (rooms[room] == ActiveRoom)
	{
		return false;
	}
	if (!rooms[room]->IsAvailable())
	{
		return false;
	}
	DialogBoxBase::HideAll();
	SetupBox::SetCurrentActiveBox(NULL);
	FadeLevel = 1.2f;
	FadeTarget = 0.0f;
	TempleRoom* old_room = ActiveRoom;
	SetActiveRoom(room);
	ActiveRoom->camera->Reinit();
	ActiveRoom->TriggerIntroCamera(true, &old_room->camera->ZoomerPos, &old_room->camera->ZoomerFoc);
	ActiveRoom->camera->field_0x438 = 1;
	ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	InnerRoom::FastCloseDoor();
	SetSelectedRoom(TEMPLE_ROOM_COUNT);
	return true;
}

void Temple::Update()
{
	Citadel* citadel = GGame::g_game->MyPlayer()->citadel.Get();
	if (citadel && citadel->People)
	{
		citadel->People->Update((int)LH3DTech::g_delta_time * 0.001f);
	}
	if (ActiveRoom == rooms[TEMPLE_ROOM_CREATURE])
	{
		field_0x50 += LH3DTech::g_delta_time;
	}
	else
	{
		field_0x50 -= LH3DTech::g_delta_time;
	}
	field_0x50 = field_0x50 > 0 ? (field_0x50 < 0x7f0 ? field_0x50 : 0x7f0) : 0;
	if (ActiveRoom)
	{
		if (ActiveRoom->camera->State == INNER_CAMERA_STATE_THROUGH_DOOR)
		{
			if (CurrentRoom != TEMPLE_ROOM_COUNT)
			{
				FadeLevel = 0.0f;
				FadeTarget = 1.0f;
				FadeColour = 0xff000000;
				FadeCount = 0;
				LeaveCitadel = 1;
			}
			if (ActiveRoom->camera->field_0x128 == 1)
			{
				if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
				{
					SetSelectedRoom((TempleRoomsEnum)ActiveRoom->camera->TargetRoom);
					if (SelectedRoom && SelectedRoom->EngineInitialised)
					{
						SelectedRoom->camera->Reinit();
					}
					InnerRoom::OpenDoor(RoomDoors[ActiveRoom->camera->TargetRoom], -0.5f, 0.4f);
				}
				else
				{
					SetSelectedRoom(TEMPLE_ROOM_WORLD);
					for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
					{
						if (rooms[i] == ActiveRoom)
						{
							InnerRoom::OpenDoor(RoomDoors[i], 0.0f, 2.0f);
						}
					}
				}
			}
			else if (ActiveRoom->camera->field_0x128 == 2)
			{
				if (ActiveRoom->camera->TargetRoom == TEMPLE_ROOM_COUNT || CurrentRoom != TEMPLE_ROOM_COUNT)
				{
					FadeLevel = 1.0f;
					FadeTarget = 0.0f;
					FadeColour = 0xffffffff;
					FadeCount = 0;
					LeaveCitadel = 1;
				}
				else
				{
					TempleRoom* old_room = ActiveRoom;
					SetActiveRoom((TempleRoomsEnum)ActiveRoom->camera->TargetRoom);
					ActiveRoom->TriggerIntroCamera(true, &old_room->camera->ZoomerPos, &old_room->camera->ZoomerFoc);
					SetSelectedRoom(TEMPLE_ROOM_COUNT);
				}
			}
			else if (ActiveRoom->camera->field_0x128 == 3)
			{
				if (CurrentRoom != TEMPLE_ROOM_COUNT)
				{
					FadeLevel = 0.0f;
					FadeTarget = 1.0f;
					FadeColour = 0xff000000;
					FadeCount = 0;
					LeaveCitadel = 1;
				}
				else if (ActiveRoom->camera->TargetRoom == TEMPLE_ROOM_COUNT)
				{
					LeaveCitadel = 1;
				}
				else
				{
					FadeLevel = 1.2f;
					FadeTarget = 0.0f;
					TempleRoom* old_room = ActiveRoom;
					SetActiveRoom((TempleRoomsEnum)old_room->camera->TargetRoom);
					ActiveRoom->camera->Reinit();
					ActiveRoom->TriggerIntroCamera(true, &old_room->camera->ZoomerPos, &old_room->camera->ZoomerFoc);
					ActiveRoom->camera->field_0x438 = 1;
					ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					InnerRoom::FastCloseDoor();
					SetSelectedRoom(TEMPLE_ROOM_COUNT);
				}
			}
			else
			{
				InnerRoom::FastCloseDoor();
				SetSelectedRoom(TEMPLE_ROOM_COUNT);
			}
		}
		else
		{
			SetSelectedRoom(TEMPLE_ROOM_COUNT);
		}
		if (ActiveRoom->IsAvailable() == 1)
		{
			ActiveRoom->Update();
		}
		else
		{
			SetActiveRoom(TEMPLE_ROOM_COUNT);
		}
	}
	if (!ActiveRoom)
	{
		SetActiveRoom(TEMPLE_ROOM_WORLD);
	}
	if (SelectedRoom && SelectedRoom->IsAvailable() == 1)
	{
		SelectedRoom->Update();
	}
	InnerRoom::UpdateDoorState((int)LH3DTech::g_delta_time * 0.001f);
	if (LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		LeaveCitadel = 0;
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

void Temple::Draw()
{
	LHPoint old_sun = LH3DTech::g_sun_light;
	LH3DTech::SetSun(LHPoint(-1000.0f, 1000.0f, -500.0f));
	float        alignment = 1.0f - GLandAlignement::TargetAlignement;
	unsigned int tick = GetTickCount();
	float        angle = (float)((tick >> 3) & 0x1ff) * 0.01227184630308513f;
	CitadelColour = 0xffffffff;
	CitadelSpecular = 0;
	if (alignment < 0.0f)
	{
		CitadelColour = 0xffffafa0;
		CitadelSpecular.r = (uint8_t)((sin(angle + 4.1887903f) + 1.0) * 11.0);
		CitadelSpecular.g = 0;
		CitadelSpecular.b = 0;
	}
	else
	{
		CitadelSpecular.r = (uint8_t)(sin(angle) * 11.0 + 22.0);
		CitadelSpecular.g = (uint8_t)(sin(angle + 2.0943951f) * 11.0 + 22.0);
		CitadelSpecular.b = (uint8_t)(sin(angle + 4.1887903f) * 11.0 + 22.0);
	}
	CitadelColour.a = 0xff;
	CitadelSpecular.a = 0xff;
	int amount = (int)(fabs(alignment) * 255.0);
	CitadelColour = LH3D_BLEND_COLOR(0xffffffff, CitadelColour.GetColor(), amount);
	CitadelSpecular = LH3D_BLEND_COLOR(0, CitadelSpecular.GetColor(), amount);
	float fog_min = ActiveRoom ? ActiveRoom->field_0xe4 : 30.0f;
	field_0x2c = fog_min;
	float fog_max = ActiveRoom ? ActiveRoom->field_0xe8 : 80.0f;
	field_0x30 = fog_max;
	field_0x34 = CitadelColour.r * 0.4f;
	field_0x38 = CitadelColour.g * 0.4f;
	field_0x3c = CitadelColour.b * 0.4f;
	field_0x40 = 100.0f;
	LH3DPrimitive::CalcFogTable(field_0x34, field_0x38, field_0x3c, 100.0f, fog_min, fog_max);
	TempleHandVisible = true;
	bool world_drawn = false;
	if (ActiveRoom && ActiveRoom->IsAvailable() == 1)
	{
		ActiveRoom->camera->PreDraw();
		if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
		{
			world_drawn = true;
		}
		ActiveRoom->PreToolTipProcess();
		ActiveRoom->PreDraw();
		ActiveRoom->Draw();
		ActiveRoom->PostToolTipProcess();
	}
	if (SelectedRoom)
	{
		if (SelectedRoom->IsAvailable() == 1)
		{
			SelectedRoom->PreDraw();
			SelectedRoom->Draw();
		}
	}
	else if (ActiveRoom != rooms[TEMPLE_ROOM_WORLD])
	{
		if (!world_drawn)
		{
			rooms[TEMPLE_ROOM_WORLD]->PreDraw();
		}
		((WorldRoom*)rooms[TEMPLE_ROOM_WORLD])->DrawDoors();
	}
	if (ActiveRoom)
	{
		ActiveRoom->DrawHand();
	}
	LH3DTech::SetSun(old_sun);
}

void Temple::SetActiveRoom(TempleRoomsEnum room)
{
	if (ActiveRoom)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_STATE_NONE;
		TempleSelectedControl = 0;
	}
	if (ActiveRoom != rooms[room])
	{
		TempleMoveButtonHeld = 0;
		TempleApplyButtonHeld = 0;
		TempleHandDirection.Set(0.0f, 0.0f, 0.0f);
		TempleHandPos.Set(0.0f, 0.0f, 0.0f);
		TempleHandUp.Set(0.0f, 1.0f, 0.0f);
		rooms[room]->OnEnterRoom();
	}
	ActiveRoom = rooms[room];
	if (SelectedRoom == ActiveRoom)
	{
		SelectedRoom = NULL;
	}
	if (ActiveRoom)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_STATE_NONE;
		TempleSelectedControl = 0;
	}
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

bool32_t Temple::ProcessKey(LH_KEY key, unsigned short modifier)
{
	if (key == KB_ESCAPE && modifier == 0)
	{
		if (ActiveRoom == rooms[TEMPLE_ROOM_SAVE_GAME] && CurrentRoom != TEMPLE_ROOM_COUNT)
		{
			if (GGame::g_game)
			{
				GGame::g_game->LeaveInsideCitadel();
				return true;
			}
			return true;
		}
		else if (ActiveRoom != rooms[TEMPLE_ROOM_WORLD])
		{
			GoToRoom(TEMPLE_ROOM_WORLD);
			return true;
		}
		else
		{
			if (GGame::g_game)
			{
				GGame::g_game->LeaveInsideCitadel();
			}
			return true;
		}
	}
	int action = GGame::g_game->control_map->GetActionFromKeys(key, GGame::GetKeyFromModifier(modifier));
	if (action != -1 && DoAction((BINDABLE_ACTIONS)action))
	{
		return true;
	}
	if (ActiveRoom)
	{
		ActiveRoom->UpdateKeyboard(key, modifier);
		return true;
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
