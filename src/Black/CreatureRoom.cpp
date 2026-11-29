#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureRoom.h"

#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For memset, strcpy */
#include <windows.h> /* For GetTickCount, MAX_PATH */
#include <wchar.h>   /* For wcscpy */

#include <chlasm/AudioSFX.h>      /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */
#include <chlasm/LHSample.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>  /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>       /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>        /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h> /* For class ScriptedScreenShot */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>    /* For struct LH_SamplePlayOptions */
#include <Lionhead/LHLib/ver5.0/LHJpeg.h>                    /* For class LHJpeg */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                     /* For operator new(size_t, const char*, uint32_t) */

#include "Audio.h"                   /* For class GAudio */
#include "HelpText.h"                /* For struct HelpTextDataBase */
#include "Creature.h"                /* For class Creature */
#include "CreatureRoomCamera.h"      /* For class CreatureRoomCamera */
#include "CreatureMental.h"          /* For struct CreatureMental */
#include "CreatureRoomScreenShots.h" /* For CreatureRoomScreenShots::Names */
#include "Game.h"                    /* For class GGame */
#include "Global.h"                  /* For struct GGlobal */
#include "InnerCamera.h"             /* For struct InnerCamera */
#include "PathCreator.h"             /* For struct PathCreator */
#include "Player.h"                  /* For class GPlayer */
#include "Temple.h"                  /* For struct Temple */
#include "WorldRoom.h"               /* For WorldRoom::RoomsAvailable */

#include "ColourConstants.h" /* For White */

#define CREATURE_ROOM_ENGINE_PATH         "Data\Citadel\engine\\"
#define NUM_SCROLL_SQUEAKS                (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define CREATURE_ROOM_SCROLL_CAMERA_PITCH -30.0f

enum CREATURE_ROOM_SCROLL
{
	CREATURE_ROOM_SCROLL_NONE = 0,
	CREATURE_ROOM_SCROLL_CREATURE = 1,
	CREATURE_ROOM_SCROLL_LIKES = 2,
	CREATURE_ROOM_SCROLL_ACTIONS_LEARNT = 3,
	CREATURE_ROOM_SCROLL_MAGIC = 4
};

// BW1W120 00789bb0
static void SetCreatureScrollToolTip(bool32_t highlighted, bool32_t zoomed, bool32_t scrollable);

CreatureRoom::CreatureRoom() : TempleRoom("Creature Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREATURE_ROOM_ENGINE_PATH "creaturelo.l3d"
	                                                          : CREATURE_ROOM_ENGINE_PATH "creature.l3d",
	               CREATURE_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	for (int shot = 0; shot < CREATURE_ROOM_NUM_SCREEN_SHOTS; shot++)
	{
		wcscpy(CreatureRoomScreenShots::Names[shot],
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_PAUSE_STATS_01));
	}
	strcpy(HelpScriptName, "CitadelCreatureRoomHelp");
	field_0x46c = 0;
}

void CreatureRoom::PreToolTipProcess()
{
	TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
	TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipSet = false;
	if (camera->HighlightedDoor == 0 && MouseState == TEMPLE_ROOM_MOUSE_STATE_NONE)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_41;
	}
	CreatureRoomCamera* creatureCamera = static_cast<CreatureRoomCamera*>(camera);
	if (creatureCamera->TransitionDuration == 1.0)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
	}
	int group = creatureCamera->HoveredGroup;
	if (group != -1)
	{
		if (group == 3 || group == 2 || group == 1)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			if (creatureCamera->TransitionDuration == 1.0)
			{
				TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
			}
			else
			{
				TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
			}
		}
		else if (group == 4)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_EXIT_TEMPLE;
		}
		else if (group == 0)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_109;
		}
	}
}

void ApplyCitadelColoring(unsigned long& colour, unsigned long& specular)
{
	specular = Temple::CitadelSpecular.GetColor();
	unsigned long packedColour = colour;
	unsigned long citadelColour = Temple::CitadelColour.GetColor();
	unsigned long red = ((packedColour >> 16) & 0xff) * ((citadelColour >> 8) & 0xff00);
	unsigned long alpha = ((citadelColour >> 8) & 0xff0000) * (packedColour >> 24);
	unsigned long green = ((packedColour >> 8) & 0xff) * ((citadelColour >> 8) & 0xff);
	unsigned long blue = (citadelColour & 0xff) * (packedColour & 0xff);
	colour = (((red | (alpha & 0xff00ffff)) & 0xffff00ff | green) & 0xffffff00) | (blue >> 8);
}

void CreatureRoom::Update()
{
	TempleRoom::Update();
	if (Temple::LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		Temple::LeaveCitadel = false;
	}
	else
	{
		UpdateBeltsAndMedals();
	}
}

bool32_t CreatureRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return TempleRoom::UpdateMouse(coord, message);
}

uint32_t CreatureRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return TempleRoom::UpdateKeyboard(key, modifiers);
}

void CreatureRoom::MakeCreatureScrollText(bool32_t use_scroll_submesh)
{
	ClearText(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NAME, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AGE, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN, 0);
	EndText(CreatureScrollText);
	if (use_scroll_submesh)
	{
		CreatureScrollNumLines = FormatTextureForScroll(CreatureScrollTexture, ScrollFont, CreatureScrollText,
		                                                CreatureScrollOffset, CreatureScrollSubMesh);
	}
	else
	{
		CreatureScrollNumLines =
			FormatTextureForScroll(CreatureScrollTexture, ScrollFont, CreatureScrollText, CreatureScrollOffset, NULL);
	}
	LH3DTexture* texture = CreatureScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreatureRoom::MakeActionsLearntScrollText(bool32_t use_scroll_submesh)
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	if (creature != NULL)
	{
		ClearText(ActionsLearntScrollText);
		AddText(ActionsLearntScrollText, HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE, 0);
		AddNewLine(ActionsLearntScrollText);
		for (unsigned long action = 1; action < 6; action++)
		{
			CreatureMental* mind = creature->mind;
			AddText(ActionsLearntScrollText,
			        mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action)
			            ? HELP_TEXT_CREATURE_LESSON_LEARN_NORMAL_ACTION_01 + action
			            : HELP_TEXT_CREATURE_LESSON_HASNT_LEARN_NORMAL_ACTION_01 + action,
			        0);
			AddNewLine(ActionsLearntScrollText);
		}
		EndText(ActionsLearntScrollText);
		if (use_scroll_submesh)
		{
			ActionsLearntScrollNumLines =
				FormatTextureForScroll(ActionsLearntScrollTexture, ScrollFont, ActionsLearntScrollText,
			                           ActionsLearntScrollOffset, ActionsLearntScrollSubMesh);
		}
		else
		{
			ActionsLearntScrollNumLines = FormatTextureForScroll(
				ActionsLearntScrollTexture, ScrollFont, ActionsLearntScrollText, ActionsLearntScrollOffset, NULL);
		}
		LH3DTexture* texture = ActionsLearntScrollMaterial->texture;
		uint32_t     textureType = texture->GetType();
		if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			texture->ReloadPending = true;
		}
	}
}

bool32_t CreatureRoom::CreatureScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_CREATURE;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelCreatureRoomAttributesScroll");
	}
	return true;
}

inline void UpdateCreatureRoomScrollSound(long offset, long previous_offset, bool32_t& sound_played)
{
	if (offset == previous_offset)
	{
		sound_played = false;
		return;
	}
	if (sound_played)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS,
	                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	sound_played = true;
}

bool32_t CreatureRoom::CreatureScrollCreatureGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreatureScrollOffset;
		CreatureScrollOffset -= data.ScrollAmount;
		CreatureScrollOffset = FindProperTextOffset(CreatureScrollNumLines, CreatureScrollOffset);
		if (!ScrollSubMeshFocused)
		{
			MakeCreatureScrollText(false);
		}
		UpdateCreatureRoomScrollSound(CreatureScrollOffset, previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = CreatureScrollMaterial;
	if (data.Highlighted)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE;
		ToolTipSet = true;
	}
	SetCreatureScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0,
	                         SelectedScroll == CREATURE_ROOM_SCROLL_CREATURE);
	return true;
}

bool32_t CreatureRoom::CreatureScrollFightSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_ACTIONS_LEARNT;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelCreatureRoomActionsLearntScroll");
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollFightGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = ActionsLearntScrollOffset;
		ActionsLearntScrollOffset -= data.ScrollAmount;
		ActionsLearntScrollOffset = FindProperTextOffset(ActionsLearntScrollNumLines, ActionsLearntScrollOffset);
		if (!ScrollSubMeshFocused)
		{
			MakeActionsLearntScrollText(false);
		}
		UpdateCreatureRoomScrollSound(ActionsLearntScrollOffset, previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = ActionsLearntScrollMaterial;
	if (data.Highlighted)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE;
		ToolTipSet = true;
	}
	SetCreatureScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0,
	                         SelectedScroll == CREATURE_ROOM_SCROLL_ACTIONS_LEARNT);
	return true;
}

bool32_t CreatureRoom::CreatureScrollLikesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_LIKES;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelCreatureRoomLikesScroll");
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollLikesGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = PersonalityScrollOffset;
		PersonalityScrollOffset -= data.ScrollAmount;
		PersonalityScrollOffset = FindProperTextOffset(PersonalityScrollNumLines, PersonalityScrollOffset);
		if (!ScrollSubMeshFocused)
		{
			MakePersonalityScrollText(false);
		}
		UpdateCreatureRoomScrollSound(PersonalityScrollOffset, previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = PersonalityScrollMaterial;
	if (data.Highlighted)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_ROOM_LIKES_SCROLL_TITLE;
		ToolTipSet = true;
	}
	SetCreatureScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0,
	                         SelectedScroll == CREATURE_ROOM_SCROLL_LIKES);
	return true;
}

bool32_t CreatureRoom::CreatureScrollMagicSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_MAGIC;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelCreatureRoomMagicScroll");
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollMagicGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MagicScrollOffset;
		MagicScrollOffset -= data.ScrollAmount;
		MagicScrollOffset = FindProperTextOffset(MagicScrollNumLines, MagicScrollOffset);
		if (!ScrollSubMeshFocused)
		{
			MakeMagicScrollText(false);
		}
		UpdateCreatureRoomScrollSound(MagicScrollOffset, previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = MagicScrollMaterial;
	if (data.Highlighted)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_ROOM_MAGIC_SCROLL_TITLE;
		ToolTipSet = true;
	}
	SetCreatureScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0,
	                         SelectedScroll == CREATURE_ROOM_SCROLL_MAGIC);
	return true;
}

void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		LHJpeg jpeg;
		jpeg.SetFilename(ScreenShotFileName);
		jpeg.SetImageHeader(400, 300);
		jpeg.SetSourceBuffer(reinterpret_cast<char*>(ScreenShotBuffer));
		jpeg.Compress();
		delete[] ScreenShotBuffer;
		ScreenShotBuffer = NULL;
		ScriptedScreenShot::g_b_fullscreen_ready = false;
	}
}

void CreatureRoom::TakeScreenShot(uint8_t index, wchar_t* name)
{
	ScreenShotBuffer = NEW(1837) uint8_t[0x57e40];
	ScriptedScreenShot::Shot shot;
	shot.FullScreen = ScreenShotBuffer;
	GGame::g_game->path_creator.GetCurrentUserPath(ScreenShotFileName);
	sprintf(ScreenShotFileName, "%s\creatureshot_%i.jpg", ScreenShotFileName, index);
	ScriptedScreenShot::Request(&shot, true, NULL, NULL);
	wcscpy(CreatureRoomScreenShots::Names[index], name);
}

bool32_t CreatureRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		if (GGame::g_game->MyPlayer()->creature.Get() != NULL)
		{
			return true;
		}
	}
	if (GGame::g_game->MyPlayer()->creature.Get() != NULL && WorldRoom::RoomsAvailable)
	{
		return true;
	}
	return false;
}

static void SetCreatureScrollToolTip(bool32_t highlighted, bool32_t zoomed, bool32_t scrollable)
{
	if (highlighted)
	{
		if (zoomed && scrollable)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_SCROLL;
			TempleRoom::ToolTipAlign = static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
			CreatureRoom::ToolTipSet = true;
		}
	}
	else if (zoomed)
	{
		if (!CreatureRoom::ToolTipSet)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		}
	}
}

bool32_t (*CreatureRoom::ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureScrollCreatureSet,
	CreatureScrollFightSet,
	CreatureScrollLikesSet,
	CreatureScrollMagicSet,
};
bool32_t (*CreatureRoom::ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureScrollCreatureGet,
	CreatureScrollFightGet,
	CreatureScrollLikesGet,
	CreatureScrollMagicGet,
};
ControlDescriptionData CreatureRoom::Controls[CREATURE_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_CREATURE"},
	{"LH_SCROLL_FIGHT"},
	{"LH_SCROLL_LIKES"},
	{"LH_SCROLL_MAGIC"},
};

char          CreatureRoom::ScreenShotFileName[0x104];
unsigned long CreatureRoom::MagicScrollNumLines = 0;
wchar_t       CreatureRoom::MagicScrollText[0x2000];
unsigned long CreatureRoom::PersonalityScrollNumLines = 0;
wchar_t       CreatureRoom::PersonalityScrollText[0x2000];
unsigned long CreatureRoom::ActionsLearntScrollNumLines = 0;
wchar_t       CreatureRoom::ActionsLearntScrollText[0x2000];
unsigned long CreatureRoom::CreatureScrollNumLines = 0;
wchar_t       CreatureRoom::CreatureScrollText[0x2000];
long          CreatureRoom::CreatureScrollOffset = 0;
long          CreatureRoom::ActionsLearntScrollOffset = 0;
long          CreatureRoom::PersonalityScrollOffset = 0;
long          CreatureRoom::MagicScrollOffset = 0;
uint8_t*      CreatureRoom::ScreenShotBuffer = NULL;
LH3DTexture*  CreatureRoom::CreatureScrollTexture = NULL;
LH3DMaterial* CreatureRoom::CreatureScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::ActionsLearntScrollTexture = NULL;
LH3DMaterial* CreatureRoom::ActionsLearntScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::PersonalityScrollTexture = NULL;
LH3DMaterial* CreatureRoom::PersonalityScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::MagicScrollTexture = NULL;
LH3DMaterial* CreatureRoom::MagicScrollMaterial = NULL;
bool32_t      CreatureRoom::ToolTipSet = false;
SubmeshName*  CreatureRoom::ActionsLearntScrollSubMesh = NULL;
SubmeshName*  CreatureRoom::PersonalityScrollSubMesh = NULL;
SubmeshName*  CreatureRoom::MagicScrollSubMesh = NULL;
SubmeshName*  CreatureRoom::CreatureScrollSubMesh = NULL;
int           CreatureRoom::SelectedScroll = 0;
bool32_t      CreatureRoom::ScrollSubMeshFocused = false;
