#include "CreditsRoom.h"

#include <string.h>  /* For _stricmp, memset, strcpy */
#include <windows.h> /* For GetTickCount */

#include <chlasm/AudioSFX.h>      /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */
#include <chlasm/LHSample.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For struct GatheringText */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For struct LH_SamplePlayOptions */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For LHSPrintfW */

#include "Audio.h"           /* For class GAudio */
#include "ColourConstants.h" /* For White */
#include "DialogBoxBase.h"   /* For class DialogBoxBase */
#include "FrontEnd.h"        /* For struct FrontEnd */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "GameTimeConstants.h"
#include "Global.h"          /* For struct GGlobal */
#include "HelpSystem.h"      /* For class HelpSystem */
#include "HelpText.h"        /* For struct HelpTextDataBase */
#include "HistoryBox.h"      /* For class HistoryBox */
#include "InnerCamera.h"     /* For struct InnerCamera */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoom.h"       /* For class WorldRoom */
#include "WorldRoomCamera.h" /* For enum WORLD_ROOM_DOOR */

#define NUM_SCROLL_SQUEAKS (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)

#define CREDITS_ROOM_NUM_PAGES            7
#define CREDITS_ROOM_MAX_DID_YOU_KNOW     48
#define CREDITS_ROOM_TEXT_SIZE            0x2000
#define CREDITS_ROOM_ENGINE_PATH          "data\\citadel\\engine\\"
#define CREDITS_ROOM_SCROLL_TEXTURE_PATH  "Data\\Textures\\ChallengeScroll.raw"
#define CREDITS_ROOM_SCROLL_TEXTURE_FLAGS (LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA)
#define CREDITS_ROOM_SCROLL_CAMERA_PITCH  -30.0f
#define CREDITS_ROOM_ZOOM_THRESHOLD       0.5
#define CREDITS_ROOM_SIGN_FADE            0x3fc
#define CREDITS_ROOM_HISTORY_LINES        5

// BW1W120 00e36120
extern bool32_t NameScrollsOverride;

static wchar_t* CreditsNames[] = {
	L"Andy Bass",         L"Pete Hawley",    L"Claire Hedley",     L"Steve Jackson",       L"Tim Rance",
	L"Georg Backer",      L"Andy Robson",    L"Russell Shaw",      L"Nathan Smethurst",    L"Jeff Brutus",
	L"Jannice Nussey",    L"James Leach",    L"Scawen Roberts",    L"Jean-Claude Cottier", L"Ben Irwin",
	L"Paul McLaughlin",   L"Paul Nettleton", L"Christian Bravery", L"Mark Healey",         L"Alex Evans",
	L"Jeremy Chatelaine", L"Ken Malcolm",    L"Jamie Durrant",     L"Jason Hutchins",      L"Jonty Barnes",
	L"Oliver Purkiss",    L"Peter Molyneux", L"Mark Webley",       L"Steve Lawrie",        L"Giles Jermy",
	L"Richard Evans",     L"Eric Bailey",    L"Daniel Deptford",
};

static char* SignNames[CREDITS_ROOM_NUM_PAGES] = {
	"SIGN CONTROL", "SIGN CREATURE", "SIGN CREDITS", "SIGN DIDYOUKNOW", "SIGN HISTORY", "SIGN MIRACLES", "SIGN VILLAGE",
};

static wchar_t       CreditsText[CREDITS_ROOM_TEXT_SIZE];
static LH3DTexture*  CreditsTexture;
static LH3DMaterial* CreditsMaterial;
static long          CreditsScrollOffset;
static unsigned long CreditsScrollLines;
static SubmeshName*  CreditsSubMesh;

static wchar_t       NavigationText[CREDITS_ROOM_TEXT_SIZE];
static uint32_t      NavigationDidYouKnows[CREDITS_ROOM_MAX_DID_YOU_KNOW];
static LH3DTexture*  NavigationTexture;
static LH3DMaterial* NavigationMaterial;
static long          NavigationScrollOffset;
static unsigned long NavigationScrollLines;
static SubmeshName*  NavigationSubMesh;

static wchar_t       CreatureText[CREDITS_ROOM_TEXT_SIZE];
static uint32_t      CreatureDidYouKnows[CREDITS_ROOM_MAX_DID_YOU_KNOW];
static LH3DTexture*  CreatureTexture;
static LH3DMaterial* CreatureMaterial;
static long          CreatureScrollOffset;
static unsigned long CreatureScrollLines;
static SubmeshName*  CreatureSubMesh;

static wchar_t       VillageLifeText[CREDITS_ROOM_TEXT_SIZE];
static uint32_t      VillageLifeDidYouKnows[CREDITS_ROOM_MAX_DID_YOU_KNOW];
static LH3DTexture*  VillageLifeTexture;
static LH3DMaterial* VillageLifeMaterial;
static long          VillageLifeScrollOffset;
static unsigned long VillageLifeScrollLines;
static SubmeshName*  VillageLifeSubMesh;

static wchar_t       MiraclesText[CREDITS_ROOM_TEXT_SIZE];
static uint32_t      MiraclesDidYouKnows[CREDITS_ROOM_MAX_DID_YOU_KNOW];
static LH3DTexture*  MiraclesTexture;
static LH3DMaterial* MiraclesMaterial;
static long          MiraclesScrollOffset;
static unsigned long MiraclesScrollLines;
static SubmeshName*  MiraclesSubMesh;

static wchar_t       MiscText[CREDITS_ROOM_TEXT_SIZE];
static uint32_t      MiscDidYouKnows[CREDITS_ROOM_MAX_DID_YOU_KNOW];
static LH3DTexture*  MiscTexture;
static LH3DMaterial* MiscMaterial;
static long          MiscScrollOffset;
static unsigned long MiscScrollLines;
static SubmeshName*  MiscSubMesh;

static wchar_t       HistoryText[CREDITS_ROOM_TEXT_SIZE];
static LH3DTexture*  HistoryTexture;
static LH3DMaterial* HistoryMaterial;
static long          HistoryScrollOffset;
static unsigned long HistoryScrollLines;
static SubmeshName*  HistorySubMesh;

static wchar_t      ReservedText[CREDITS_ROOM_TEXT_SIZE];
static SubmeshName* ReservedSubMesh0;
static SubmeshName* ReservedSubMesh1;
static int          CurrentPage;
static bool32_t     ScrollTextsFormatted;

static bool32_t (*ControlSetCallbacks[CREDITS_ROOM_NUM_PAGES])(CallbackData& data) = {
	CreditsRoom::CreditsScrollCreditsSet,  CreditsRoom::CreditsScrollNavigationSet,
	CreditsRoom::CreditsScrollCreatureSet, CreditsRoom::CreditsScrollVillageLifeSet,
	CreditsRoom::CreditsScrollMiraclesSet, CreditsRoom::CreditsScrollMiscalaneusSet,
	CreditsRoom::CreditsScrollHistorySet,
};

static bool32_t (*ControlGetCallbacks[CREDITS_ROOM_NUM_PAGES])(CallbackData& data) = {
	CreditsRoom::CreditsScrollCreditsGet,  CreditsRoom::CreditsScrollNavigationGet,
	CreditsRoom::CreditsScrollCreatureGet, CreditsRoom::CreditsScrollVillageLifeGet,
	CreditsRoom::CreditsScrollMiraclesGet, CreditsRoom::CreditsScrollMiscalaneusGet,
	CreditsRoom::CreditsScrollHistoryGet,
};

static ControlDescriptionData Controls[CREDITS_ROOM_NUM_PAGES] = {
	{"LH_SCROLL_LIB01"}, {"LH_SCROLL_LIB02"}, {"LH_SCROLL_LIB03"}, {"LH_SCROLL_LIB04"},
	{"LH_SCROLL_LIB05"}, {"LH_SCROLL_LIB06"}, {"LH_SCROLL_LIB07"},
};

CreditsRoom::CreditsRoom() : PictureRoomBase("Credits Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\creditslo.l3d"
	                                                          : "Data\\Citadel\\engine\\credits.l3d",
	               CREDITS_ROOM_NUM_PAGES, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-123.0f, 0.0f, 0.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_ENGINE_PATH "creditslo.l3d"
	                                                      : CREDITS_ROOM_ENGINE_PATH "credits.l3d";
	LightsName = CREDITS_ROOM_ENGINE_PATH "credits.glw";
	CameraName = CREDITS_ROOM_ENGINE_PATH "credits.cam";
	DomeMeshName = CREDITS_ROOM_ENGINE_PATH "creditsdome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_ENGINE_PATH "creditsfloorlo.l3d"
	                                                           : CREDITS_ROOM_ENGINE_PATH "creditsfloor.l3d";
	ExtraMeshName = NULL;
	RoomType = 4;
	CameraZoomMax = 30.0f;
	strcpy(HelpScriptName, "CitadelCreditsRoomHelp");
	CameraFlag = 1;
	CameraPoints[0].Set(0.0f, -0.1f, 0.1f);
	CameraPoints[2].Set(0.0f, 0.5f, -1.0f);
	CameraPoints[1].Set(0.0f, 0.1f, 0.1f);
	CameraPoints[3].Set(0.0f, -0.5f, -1.0f);
}

void CreditsRoom::MakeScrollText(LH3DTexture* texture) {}

void CreditsRoom::TriggerIntroCamera(bool param_1, Zoomer3d* param_2, Zoomer3d* param_3)
{
	TempleRoom::TriggerIntroCamera(param_1, param_2, param_3);
	HistoryPage = 0;
}

void CreditsRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CREDITS && MouseState == TEMPLE_ROOM_MOUSE_STATE_NONE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void CreditsRoom::Draw()
{
	PictureRoomBase::Draw();
	static wchar_t* signTexts[] = {
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_02),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_03),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_01),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_06),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_07),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_05),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_04),
	};
	NameScrollsOverride = true;
	DrawNameScrolls(CREDITS_ROOM_NUM_PAGES, CREDITS_ROOM_SIGN_FADE, -1, signTexts, NULL, 0.8f, 1.0f);
	NameScrollsOverride = false;
	if (camera->ZoomProgress > CREDITS_ROOM_ZOOM_THRESHOLD)
	{
		ScrollTextsFormatted = true;
		switch (CurrentPage)
		{
		case 1:
			MakeCreditsText(1);
			break;
		case 2:
			MakeNavigationText(1);
			break;
		case 3:
			MakeCreatureText(1);
			break;
		case 4:
			MakeVillageLifeText(1);
			break;
		case 5:
			MakeMiraclesText(1);
			break;
		case 6:
			MakeMiscText(1);
			break;
		case 7:
			FrontEnd::HistoryDialog->Show();
			int numHistoryEntries =
				GGame::g_game->help_system != NULL ? GGame::g_game->help_system->NumHistoryEntries : 0;
			if (HistoryPage >= numHistoryEntries)
			{
				HistoryPage = numHistoryEntries - 1;
			}
			if (HistoryPage < 0)
			{
				HistoryPage = 0;
			}
			MakeHistoryText(1);
			break;
		}
	}
	else if (ScrollTextsFormatted)
	{
		MakeCreditsText(0);
		MakeNavigationText(0);
		MakeCreatureText(0);
		MakeVillageLifeText(0);
		MakeMiraclesText(0);
		MakeMiscText(0);
		MakeHistoryText(0);
		DialogBoxBase::Hide();
		ScrollTextsFormatted = false;
	}
}

bool32_t CreditsRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return PictureRoomBase::UpdateMouse(coord, message);
}

uint32_t CreditsRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return PictureRoomBase::UpdateKeyboard(key, modifiers);
}

bool32_t CreditsRoom::CreditsScrollCreditsSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 1;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreditsGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = CreditsMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreditsScrollOffset;
		CreditsScrollOffset -= data.ScrollAmount;
		CreditsScrollOffset = FindProperTextOffset(CreditsScrollLines, CreditsScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeCreditsText(0);
		}
		if (CreditsScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 2;
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = NavigationMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = NavigationScrollOffset;
		NavigationScrollOffset -= data.ScrollAmount;
		NavigationScrollOffset = FindProperTextOffset(NavigationScrollLines, NavigationScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeNavigationText(0);
		}
		if (NavigationScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 3;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = CreatureMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreatureScrollOffset;
		CreatureScrollOffset -= data.ScrollAmount;
		CreatureScrollOffset = FindProperTextOffset(CreatureScrollLines, CreatureScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeCreatureText(0);
		}
		if (CreatureScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 4;
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = VillageLifeMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = VillageLifeScrollOffset;
		VillageLifeScrollOffset -= data.ScrollAmount;
		VillageLifeScrollOffset = FindProperTextOffset(VillageLifeScrollLines, VillageLifeScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeVillageLifeText(0);
		}
		if (VillageLifeScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 5;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = MiraclesMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MiraclesScrollOffset;
		MiraclesScrollOffset -= data.ScrollAmount;
		MiraclesScrollOffset = FindProperTextOffset(MiraclesScrollLines, MiraclesScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeMiraclesText(0);
		}
		if (MiraclesScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 6;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = MiscMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MiscScrollOffset;
		MiscScrollOffset -= data.ScrollAmount;
		MiscScrollOffset = FindProperTextOffset(MiscScrollLines, MiscScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeMiscText(0);
		}
		if (MiscScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollHistorySet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CurrentPage = 7;
	return true;
}

bool32_t CreditsRoom::CreditsScrollHistoryGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = HistoryMaterial;
	CreditsRoom* room = static_cast<CreditsRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS));
	if (data.ScrollAmount != 0)
	{
		long previousOffset = HistoryScrollOffset;
		HistoryScrollOffset -= data.ScrollAmount;
		HistoryScrollOffset = FindProperTextOffset(CreatureScrollLines, CreatureScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_ZOOM_THRESHOLD)
		{
			MakeHistoryText(0);
		}
		if (HistoryScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
					0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

void CreditsRoom::MakeCreditsText(int page)
{
	ClearText(CreditsText);
	AddRawText(CreditsText, L"Aaron Ludlow");
	AddRawText(CreditsText, L"Alex Evans");
	AddRawText(CreditsText, L"Andy Bass");
	AddRawText(CreditsText, L"Andy Robson");
	AddRawText(CreditsText, L"Catherine Tutton");
	AddRawText(CreditsText, L"Cathy Campos");
	AddRawText(CreditsText, L"Christian Bravery");
	AddRawText(CreditsText, L"Claire Hedley");
	AddRawText(CreditsText, L"Daniel Deptford");
	AddRawText(CreditsText, L"Eric Bailey");
	AddRawText(CreditsText, L"Georg Backer");
	AddRawText(CreditsText, L"Giles Jermy");
	AddRawText(CreditsText, L"James Leach");
	AddRawText(CreditsText, L"Jamie Durrant");
	AddRawText(CreditsText, L"Janice Nussey");
	AddRawText(CreditsText, L"Jason Hutchens");
	AddRawText(CreditsText, L"Jean-Claude Cottier");
	AddRawText(CreditsText, L"Jeremy Chatelaine");
	AddRawText(CreditsText, L"Joe Borthwick");
	AddRawText(CreditsText, L"Jonty Barnes");
	AddRawText(CreditsText, L"Ken Malcolm");
	AddRawText(CreditsText, L"Mark Healey");
	AddRawText(CreditsText, L"Mark Webley");
	AddRawText(CreditsText, L"Nathan Smethurst");
	AddRawText(CreditsText, L"Oliver Purkiss");
	AddRawText(CreditsText, L"Paul McLaughlin");
	AddRawText(CreditsText, L"Paul Nettleton");
	AddRawText(CreditsText, L"Pete Hawley");
	AddRawText(CreditsText, L"Peter Molyneux");
	AddRawText(CreditsText, L"Richard Evans");
	AddRawText(CreditsText, L"Russell Shaw");
	AddRawText(CreditsText, L"Scawen Roberts");
	AddRawText(CreditsText, L"Steve Jackson");
	AddRawText(CreditsText, L"Steve Lawrie");
	AddRawText(CreditsText, L"Thomas Barnet-Lamb");
	AddRawText(CreditsText, L"Tim Rance");
	EndText(CreditsText);
	if (page)
	{
		CreditsScrollLines =
			FormatTextureForScroll(CreditsTexture, ScrollFont, CreditsText, CreditsScrollOffset, CreditsSubMesh);
	}
	else
	{
		CreditsScrollLines = FormatTextureForScroll(CreditsTexture, ScrollFont, CreditsText, CreditsScrollOffset, NULL);
	}
	LH3DTexture* texture = CreditsMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeNavigationText(int page)
{
	ClearText(NavigationText);
	AddText(NavigationText, HELP_TEXT_LIBRARY_ROOM_02, 0);
	AddNewLine(NavigationText);
	for (unsigned long i = 0; i < NumNavigationDidYouKnows; i++)
	{
		AddText(NavigationText, NavigationDidYouKnows[i], 0);
		AddNewLine(NavigationText);
	}
	EndText(NavigationText);
	if (page)
	{
		NavigationScrollLines = FormatTextureForScroll(NavigationTexture, ScrollFont, NavigationText,
		                                               NavigationScrollOffset, NavigationSubMesh);
	}
	else
	{
		NavigationScrollLines =
			FormatTextureForScroll(NavigationTexture, ScrollFont, NavigationText, NavigationScrollOffset, NULL);
	}
	LH3DTexture* texture = NavigationMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeCreatureText(int page)
{
	ClearText(CreatureText);
	AddText(CreatureText, HELP_TEXT_LIBRARY_ROOM_03, 0);
	AddNewLine(CreatureText);
	for (unsigned long i = 0; i < NumCreatureDidYouKnows; i++)
	{
		AddText(CreatureText, CreatureDidYouKnows[i], 0);
		AddNewLine(CreatureText);
	}
	EndText(CreatureText);
	if (page)
	{
		CreatureScrollLines =
			FormatTextureForScroll(CreatureTexture, ScrollFont, CreatureText, CreatureScrollOffset, CreatureSubMesh);
	}
	else
	{
		CreatureScrollLines =
			FormatTextureForScroll(CreatureTexture, ScrollFont, CreatureText, CreatureScrollOffset, NULL);
	}
	LH3DTexture* texture = CreatureMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeVillageLifeText(int page)
{
	ClearText(VillageLifeText);
	AddText(VillageLifeText, HELP_TEXT_LIBRARY_ROOM_04, 0);
	AddNewLine(VillageLifeText);
	for (unsigned long i = 0; i < NumVillageLifeDidYouKnows; i++)
	{
		AddText(VillageLifeText, VillageLifeDidYouKnows[i], 0);
		AddNewLine(VillageLifeText);
	}
	EndText(VillageLifeText);
	if (page)
	{
		VillageLifeScrollLines = FormatTextureForScroll(VillageLifeTexture, ScrollFont, VillageLifeText,
		                                                VillageLifeScrollOffset, VillageLifeSubMesh);
	}
	else
	{
		VillageLifeScrollLines =
			FormatTextureForScroll(VillageLifeTexture, ScrollFont, VillageLifeText, VillageLifeScrollOffset, NULL);
	}
	LH3DTexture* texture = VillageLifeMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiraclesText(int page)
{
	ClearText(MiraclesText);
	AddText(MiraclesText, HELP_TEXT_LIBRARY_ROOM_05, 0);
	AddNewLine(MiraclesText);
	for (unsigned long i = 0; i < NumMiraclesDidYouKnows; i++)
	{
		AddText(MiraclesText, MiraclesDidYouKnows[i], 0);
		AddNewLine(MiraclesText);
	}
	EndText(MiraclesText);
	if (page)
	{
		MiraclesScrollLines =
			FormatTextureForScroll(MiraclesTexture, ScrollFont, MiraclesText, MiraclesScrollOffset, MiraclesSubMesh);
	}
	else
	{
		MiraclesScrollLines =
			FormatTextureForScroll(MiraclesTexture, ScrollFont, MiraclesText, MiraclesScrollOffset, NULL);
	}
	LH3DTexture* texture = MiraclesMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiscText(int page)
{
	ClearText(MiscText);
	AddText(MiscText, HELP_TEXT_LIBRARY_ROOM_06, 0);
	AddNewLine(MiscText);
	for (unsigned long i = 0; i < NumMiscDidYouKnows; i++)
	{
		AddText(MiscText, MiscDidYouKnows[i], 0);
		AddNewLine(MiscText);
	}
	EndText(MiscText);
	if (page)
	{
		MiscScrollLines = FormatTextureForScroll(MiscTexture, ScrollFont, MiscText, MiscScrollOffset, MiscSubMesh);
	}
	else
	{
		MiscScrollLines = FormatTextureForScroll(MiscTexture, ScrollFont, MiscText, MiscScrollOffset, NULL);
	}
	LH3DTexture* texture = MiscMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeHistoryText(int page)
{
	ClearText(HistoryText);
	AddText(HistoryText, HELP_TEXT_LIBRARY_ROOM_07, 0);
	AddNewLine(HistoryText);
	for (int i = 0; i < CREDITS_ROOM_HISTORY_LINES; i++)
	{
		HelpHistoryLine* line = GGame::g_game->help_system->GetFromHistory(HistoryPage + i);
		if (line == NULL)
		{
			continue;
		}
		if (HistoryPage + i > 0)
		{
			AddRawText(HistoryText,
			           LHSPrintfW(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_06),
			                      HistoryPage + i));
		}
		switch (line->Narrator)
		{
		case HELP_TEXT_NARRATOR_GOOD_SPIRIT:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_131));
			break;
		case HELP_TEXT_NARRATOR_EVIL_SPIRIT:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_128));
			break;
		case HELP_TEXT_NARRATOR_WOMAN:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_18));
			break;
		case HELP_TEXT_NARRATOR_MAN:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_17));
			break;
		case HELP_TEXT_NARRATOR_OGRE:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_133));
			break;
		case HELP_TEXT_NARRATOR_KHAZAR:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_79));
			break;
		case HELP_TEXT_NARRATOR_LETHYS:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_82));
			break;
		case HELP_TEXT_NARRATOR_NEMESIS:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_95));
			break;
		case HELP_TEXT_NARRATOR_BOY:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_16));
			break;
		case HELP_TEXT_NARRATOR_BIG_VOICE:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_15));
			break;
		case HELP_TEXT_NARRATOR_TRAINER:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_134));
			break;
		default:
			AddRawText(HistoryText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_135));
			break;
		}
		AddNewLine(HistoryText);
		AddText(HistoryText, line->Text, 0);
		AddNewLine(HistoryText);
		AddNewLine(HistoryText);
	}
	EndText(HistoryText);
	if (page)
	{
		HistoryScrollLines =
			FormatTextureForScroll(HistoryTexture, ScrollFont, HistoryText, HistoryScrollOffset, HistorySubMesh);
	}
	else
	{
		HistoryScrollLines = FormatTextureForScroll(HistoryTexture, ScrollFont, HistoryText, HistoryScrollOffset, NULL);
	}
	LH3DTexture* texture = HistoryMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	HistoryPage = 0;
	CreditsTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	NavigationTexture =
		LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	CreatureTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	HistoryTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	VillageLifeTexture =
		LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	MiraclesTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	MiscTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	CreditsMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, CreditsTexture);
	NavigationMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, NavigationTexture);
	CreatureMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, CreatureTexture);
	HistoryMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, HistoryTexture);
	VillageLifeMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, VillageLifeTexture);
	MiraclesMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, MiraclesTexture);
	MiscMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, MiscTexture);
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (unsigned long submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (_stricmp("LH_SCROLL_LIB01", submeshNames->Names[submeshIndex].Name) == 0)
		{
			CreditsSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB02", submeshNames->Names[submeshIndex].Name) == 0)
		{
			NavigationSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB03", submeshNames->Names[submeshIndex].Name) == 0)
		{
			CreatureSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB04", submeshNames->Names[submeshIndex].Name) == 0)
		{
			VillageLifeSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB05", submeshNames->Names[submeshIndex].Name) == 0)
		{
			MiraclesSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB06", submeshNames->Names[submeshIndex].Name) == 0)
		{
			MiscSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (_stricmp("LH_SCROLL_LIB07", submeshNames->Names[submeshIndex].Name) == 0)
		{
			HistorySubMesh = &submeshNames->Names[submeshIndex];
		}
	}
	MakeCreditsText(0);
	MakeNavigationText(0);
	MakeCreatureText(0);
	MakeVillageLifeText(0);
	MakeMiraclesText(0);
	MakeMiscText(0);
	MakeHistoryText(0);
	InitNameScrolls(SignNames, CREDITS_ROOM_NUM_PAGES);
}

template <class Resource> inline void ReleaseCreditsRoomResource(Resource* resource)
{
	if (resource != NULL)
	{
		resource->Release();
	}
}

void CreditsRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	PictureRoomBase::CloseEngine();
	ReleaseCreditsRoomResource(CreditsTexture);
	ReleaseCreditsRoomResource(NavigationTexture);
	ReleaseCreditsRoomResource(CreatureTexture);
	ReleaseCreditsRoomResource(HistoryTexture);
	ReleaseCreditsRoomResource(VillageLifeTexture);
	ReleaseCreditsRoomResource(MiraclesTexture);
	ReleaseCreditsRoomResource(MiscTexture);
	CreditsTexture = NULL;
	NavigationTexture = NULL;
	CreatureTexture = NULL;
	HistoryTexture = NULL;
	VillageLifeTexture = NULL;
	MiraclesTexture = NULL;
	MiscTexture = NULL;
	if (CreditsMaterial != NULL)
	{
		CreditsMaterial->texture = NULL;
	}
	if (NavigationMaterial != NULL)
	{
		NavigationMaterial->texture = NULL;
	}
	if (CreatureMaterial != NULL)
	{
		CreatureMaterial->texture = NULL;
	}
	if (HistoryMaterial != NULL)
	{
		HistoryMaterial->texture = NULL;
	}
	if (VillageLifeMaterial != NULL)
	{
		VillageLifeMaterial->texture = NULL;
	}
	if (MiraclesMaterial != NULL)
	{
		MiraclesMaterial->texture = NULL;
	}
	if (MiscMaterial != NULL)
	{
		MiscMaterial->texture = NULL;
	}
	CreditsMaterial = NULL;
	NavigationMaterial = NULL;
	CreatureMaterial = NULL;
	HistoryMaterial = NULL;
	VillageLifeMaterial = NULL;
	MiraclesMaterial = NULL;
	MiscMaterial = NULL;
}

bool32_t CreditsRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		return true;
	}
	return WorldRoom::RoomsAvailable;
}

bool32_t CreditsRoom::HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category)
{
	switch (category)
	{
	case DYK_NAVIGATION:
		if (NumNavigationDidYouKnows < ARRAY_SIZE(NavigationDidYouKnows))
		{
			for (unsigned long i = 0; i < NumNavigationDidYouKnows; i++)
			{
				if (NavigationDidYouKnows[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_CREATURE:
		if (NumCreatureDidYouKnows < ARRAY_SIZE(CreatureDidYouKnows))
		{
			for (unsigned long i = 0; i < NumCreatureDidYouKnows; i++)
			{
				if (CreatureDidYouKnows[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumVillageLifeDidYouKnows < ARRAY_SIZE(VillageLifeDidYouKnows))
		{
			for (unsigned long i = 0; i < NumVillageLifeDidYouKnows; i++)
			{
				if (VillageLifeDidYouKnows[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MIRACLES:
		if (NumMiraclesDidYouKnows < ARRAY_SIZE(MiraclesDidYouKnows))
		{
			for (unsigned long i = 0; i < NumMiraclesDidYouKnows; i++)
			{
				if (MiraclesDidYouKnows[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MISC:
		if (NumMiscDidYouKnows < ARRAY_SIZE(MiscDidYouKnows))
		{
			for (unsigned long i = 0; i < NumMiscDidYouKnows; i++)
			{
				if (MiscDidYouKnows[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	}
	return false;
}

void CreditsRoom::AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category)
{
	switch (category)
	{
	case DYK_NAVIGATION:
		if (NumNavigationDidYouKnows < ARRAY_SIZE(NavigationDidYouKnows))
		{
			for (unsigned long i = 0; i < NumNavigationDidYouKnows; i++)
			{
				if (NavigationDidYouKnows[i] == script_id)
				{
					return;
				}
			}
			NavigationDidYouKnows[NumNavigationDidYouKnows++] = script_id;
		}
		break;
	case DYK_CREATURE:
		if (NumCreatureDidYouKnows < ARRAY_SIZE(CreatureDidYouKnows))
		{
			for (unsigned long i = 0; i < NumCreatureDidYouKnows; i++)
			{
				if (CreatureDidYouKnows[i] == script_id)
				{
					return;
				}
			}
			CreatureDidYouKnows[NumCreatureDidYouKnows++] = script_id;
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumVillageLifeDidYouKnows < ARRAY_SIZE(VillageLifeDidYouKnows))
		{
			for (unsigned long i = 0; i < NumVillageLifeDidYouKnows; i++)
			{
				if (VillageLifeDidYouKnows[i] == script_id)
				{
					return;
				}
			}
			VillageLifeDidYouKnows[NumVillageLifeDidYouKnows++] = script_id;
		}
		break;
	case DYK_MIRACLES:
		if (NumMiraclesDidYouKnows < ARRAY_SIZE(MiraclesDidYouKnows))
		{
			for (unsigned long i = 0; i < NumMiraclesDidYouKnows; i++)
			{
				if (MiraclesDidYouKnows[i] == script_id)
				{
					return;
				}
			}
			MiraclesDidYouKnows[NumMiraclesDidYouKnows++] = script_id;
		}
		break;
	case DYK_MISC:
		if (NumMiscDidYouKnows < ARRAY_SIZE(MiscDidYouKnows))
		{
			for (unsigned long i = 0; i < NumMiscDidYouKnows; i++)
			{
				if (MiscDidYouKnows[i] == script_id)
				{
					return;
				}
			}
			MiscDidYouKnows[NumMiscDidYouKnows++] = script_id;
		}
		break;
	}
}

void CreditsRoom::DYKSave(GameOSFile& file)
{
	unsigned int i;
	unsigned int count;

	count = NumNavigationDidYouKnows;
	if (GameOSFile::WriteEnabled)
	{
		file.WriteIt(count);
		for (i = 0; i < count; i++)
		{
			file.WriteSafe(NavigationDidYouKnows[i]);
			if (!GameOSFile::WriteEnabled)
			{
				break;
			}
		}
		file.WriteIt(NumNavigationDidYouKnows);
	}
	count = NumCreatureDidYouKnows;
	if (GameOSFile::WriteEnabled)
	{
		file.WriteIt(count);
		for (i = 0; i < count; i++)
		{
			file.WriteSafe(CreatureDidYouKnows[i]);
			if (!GameOSFile::WriteEnabled)
			{
				break;
			}
		}
		file.WriteIt(NumCreatureDidYouKnows);
	}
	count = NumVillageLifeDidYouKnows;
	if (GameOSFile::WriteEnabled)
	{
		file.WriteIt(count);
		for (i = 0; i < count; i++)
		{
			file.WriteSafe(VillageLifeDidYouKnows[i]);
			if (!GameOSFile::WriteEnabled)
			{
				break;
			}
		}
		file.WriteIt(NumVillageLifeDidYouKnows);
	}
	count = NumMiraclesDidYouKnows;
	if (GameOSFile::WriteEnabled)
	{
		file.WriteIt(count);
		for (i = 0; i < count; i++)
		{
			file.WriteSafe(MiraclesDidYouKnows[i]);
			if (!GameOSFile::WriteEnabled)
			{
				break;
			}
		}
		file.WriteIt(NumMiraclesDidYouKnows);
	}
	count = NumMiscDidYouKnows;
	if (GameOSFile::WriteEnabled)
	{
		file.WriteIt(count);
		for (i = 0; i < count; i++)
		{
			file.WriteSafe(MiscDidYouKnows[i]);
			if (!GameOSFile::WriteEnabled)
			{
				break;
			}
		}
		file.WriteIt(NumMiscDidYouKnows);
	}
}

void CreditsRoom::DYKLoad(GameOSFile& file)
{
	unsigned int i;
	unsigned int count;
	file.ReadIt(count);
	for (i = 0; i < count; i++)
	{
		file.ReadSafe(NavigationDidYouKnows[i]);
	}
	file.ReadIt(NumNavigationDidYouKnows);
	file.ReadIt(count);
	for (i = 0; i < count; i++)
	{
		file.ReadSafe(CreatureDidYouKnows[i]);
	}
	file.ReadIt(NumCreatureDidYouKnows);
	file.ReadIt(count);
	for (i = 0; i < count; i++)
	{
		file.ReadSafe(VillageLifeDidYouKnows[i]);
	}
	file.ReadIt(NumVillageLifeDidYouKnows);
	file.ReadIt(count);
	for (i = 0; i < count; i++)
	{
		file.ReadSafe(MiraclesDidYouKnows[i]);
	}
	file.ReadIt(NumMiraclesDidYouKnows);
	file.ReadIt(count);
	for (i = 0; i < count; i++)
	{
		file.ReadSafe(MiscDidYouKnows[i]);
	}
	file.ReadIt(NumMiscDidYouKnows);
}

void CreditsRoom::Clear()
{
	memset(ReservedText, 0, sizeof(ReservedText));
	memset(NavigationDidYouKnows, 0, sizeof(NavigationDidYouKnows));
	memset(CreatureDidYouKnows, 0, sizeof(CreatureDidYouKnows));
	memset(VillageLifeDidYouKnows, 0, sizeof(VillageLifeDidYouKnows));
	memset(MiraclesDidYouKnows, 0, sizeof(MiraclesDidYouKnows));
	memset(MiscDidYouKnows, 0, sizeof(MiscDidYouKnows));
	memset(CreditsText, 0, sizeof(CreditsText));
	memset(NavigationText, 0, sizeof(NavigationText));
	memset(MiscText, 0, sizeof(MiscText));
	memset(CreatureText, 0, sizeof(CreatureText));
	memset(VillageLifeText, 0, sizeof(VillageLifeText));
	memset(MiraclesText, 0, sizeof(MiraclesText));
	CreditsTexture = NULL;
	NavigationTexture = NULL;
	CreatureTexture = NULL;
	HistoryTexture = NULL;
	VillageLifeTexture = NULL;
	MiraclesTexture = NULL;
	MiscTexture = NULL;
	CreditsMaterial = NULL;
	NavigationMaterial = NULL;
	CreatureMaterial = NULL;
	HistoryMaterial = NULL;
	VillageLifeMaterial = NULL;
	MiraclesMaterial = NULL;
	MiscMaterial = NULL;
	CreditsSubMesh = NULL;
	NavigationSubMesh = NULL;
	CreatureSubMesh = NULL;
	VillageLifeSubMesh = NULL;
	MiraclesSubMesh = NULL;
	MiscSubMesh = NULL;
	HistorySubMesh = NULL;
	ReservedSubMesh0 = NULL;
	ReservedSubMesh1 = NULL;
	NumNavigationDidYouKnows = 0;
	NumCreatureDidYouKnows = 0;
	NumVillageLifeDidYouKnows = 0;
	NumMiraclesDidYouKnows = 0;
	NumMiscDidYouKnows = 0;
	CreditsScrollOffset = 0;
	CreditsScrollLines = 0;
	NavigationScrollOffset = 0;
	NavigationScrollLines = 0;
	CreatureScrollOffset = 0;
	CreatureScrollLines = 0;
	VillageLifeScrollOffset = 0;
	VillageLifeScrollLines = 0;
	MiraclesScrollOffset = 0;
	MiraclesScrollLines = 0;
	MiscScrollOffset = 0;
	MiscScrollLines = 0;
	memset(HistoryText, 0, sizeof(HistoryText));
	HistoryScrollOffset = 0;
	HistoryScrollLines = 0;
	HistoryPage = 0;
	CurrentPage = 0;
}

int CreditsRoom::HistoryPage = 0;
int CreditsRoom::NumNavigationDidYouKnows = 0;
int CreditsRoom::NumCreatureDidYouKnows = 0;
int CreditsRoom::NumVillageLifeDidYouKnows = 0;
int CreditsRoom::NumMiraclesDidYouKnows = 0;
int CreditsRoom::NumMiscDidYouKnows = 0;
