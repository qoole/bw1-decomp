#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "SaveGameRoom.h"

#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For memset, strcpy */
#include <windows.h> /* For GetTickCount, MAX_PATH */

#include <chlasm/AudioSFX.h>                              /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/LHSample.h>                              /* For LH_SAMPLE_G_SCROLLSQUEAK_01 */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For struct LH_SamplePlayOptions */

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>      /* For class LHLinkedList */

#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */

#include "Audio.h"                /* For class GAudio */
#include "Global.h"               /* For struct GGlobal */
#include "alexmfc.h"              /* For struct SetupBox */
#include "TempleRoom.h"           /* For struct ControlDescriptionData */
#include "Game.h"                 /* For class GGame */
#include "WorldRoom.h"            /* For class WorldRoom */
#include "HelpText.h"             /* For struct HelpTextDataBase */
#include "DialogBoxBase.h"        /* For struct DialogBoxBase */
#include "DialogBoxSaveMessage.h" /* For class DialogBoxSaveMessage */
#include "InnerCamera.h"          /* For struct InnerCamera */
#include "Temple.h"               /* For struct Temple */

// BW1W120 00bec284
extern TempleRoomsEnum CurrentRoom;

#define NUM_SCROLL_SQUEAKS (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)

static LH3DMaterial* SavePictureMaterial;
static LH3DTexture*  SavePictureTexture;
static bool32_t      ScrollToolTipSuppressed;
static bool32_t      ScrollTextMade;
static SubmeshName*  ScrollSubMesh;
static bool32_t      ToolTipActive;
TempleSaveGame*      SaveGameRoom::CurrentSaveGame;
long                 SaveGameRoom::CurrentSlot;
bool32_t             SaveGameRoom::CurrentSlotUsed;
static unsigned long ScrollNumLines;
static long          ScrollOffset;
static LH3DMaterial* ScrollMaterial;
static LH3DTexture*  ScrollTexture;
static bool32_t      ScrollSoundPlayed;
wchar_t              SaveGameRoom::SaveGameName[64];

#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */

static LHLinkedList<TempleSaveGame*> SaveGames;
wchar_t                              SaveGameRoom::ToolTipSlotName[18];
static wchar_t                       ScrollText[SAVE_GAME_ROOM_SCROLL_TEXT_SIZE];

inline void SetSaveGameRoomToolTip(unsigned long text_id, KEYALIGN align)
{
	TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
	TempleRoom::ToolTipText = text_id;
	TempleRoom::ToolTipAlign = align;
}

TempleSaveGame::TempleSaveGame(long slot)
{
	Slot = slot;
	UpdateDateAndTime();
	memset(Name, 0, sizeof(Name));
}

TempleSaveGame::~TempleSaveGame() {}

SaveGameRoom::SaveGameRoom() : PictureRoomBase("SaveGame Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\savegamelo.l3d"
	                                                          : "Data\\Citadel\\engine\\savegame.l3d",
	               SAVE_GAME_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-87.0f, 0.0f, -87.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamelo.l3d"
	                                                      : "data\\citadel\\engine\\savegame.l3d";
	LightsName = "data\\citadel\\engine\\savegame.glw";
	CameraName = "data\\citadel\\engine\\savegame.cam";
	DomeMeshName = "data\\citadel\\engine\\savegamedome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamefloorlo.l3d"
	                                                           : "data\\citadel\\engine\\savegamefloor.l3d";
	ExtraMeshName = NULL;
	RoomType = TEMPLE_ROOM_SAVE_GAME;
	strcpy(HelpScriptName, "CitadelSaveGameRoomHelp");
}

SaveGameRoom::~SaveGameRoom()
{
	SaveGames.DeleteAll();
}

void SaveGameRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		PictureRoomBase::CloseEngine();
		SaveGames.DeleteAll();
		DestroyPictureTextures();
		ScrollTexture->Release();
		ScrollTexture = NULL;
		ScrollMaterial->texture = NULL;
		ScrollMaterial = NULL;
		SavePictureTexture->Release();
		SavePictureTexture = NULL;
		SavePictureMaterial->texture = NULL;
		SavePictureMaterial = NULL;
	}
}

void SaveGameRoom::PreToolTipProcess()
{
	SetSaveGameRoomToolTip(HELP_TEXT_TOOLTIP_MOVE, static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN |
	                                                                     KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT));
	ToolTipActive = false;
	ScrollToolTipSuppressed = false;
	if (camera->HighlightedDoor == SAVE_GAME_ROOM_EXIT_DOOR && MouseState == TEMPLE_ROOM_MOUSE_STATE_NONE)
	{
		SetSaveGameRoomToolTip(HELP_TEXT_TOOLTIP_41, KEYALIGN_ANCHOR_LEFT);
	}
}

void SaveGameRoom::Update()
{
	PictureRoomBase::Update();
}

bool32_t SaveGameRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return PictureRoomBase::UpdateMouse(coord, message);
}

uint32_t SaveGameRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return PictureRoomBase::UpdateKeyboard(key, modifiers);
}

void SaveGameRoom::FindTextureFilenameHiRes(char* filename, unsigned long slot)
{
	sprintf(filename, "save_game_picture_hires_%i.raw", slot);
}

void SaveGameRoom::FindTextureFilenameHiResAlpha(char* filename, unsigned long slot)
{
	sprintf(filename, "save_game_picture_hires_%ia.raw", slot);
}

void SaveGameRoom::FindTextureFilenameLoRes(char* filename, unsigned long slot)
{
	sprintf(filename, "save_game_picture_lores_%i.raw", slot);
}

void SaveGameRoom::FindTextureFilenameTemporary(char* filename)
{
	sprintf(filename, "save_game_picture_temporary.raw");
}

void SaveGameRoom::FindTextureFilenameHiResWithPath(char* path, unsigned long slot)
{
	char picturesPath[MAX_PATH];
	char filename[SAVE_GAME_ROOM_PICTURE_FILENAME_SIZE];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameHiRes(filename, slot);
	sprintf(path, "%s\\%s", picturesPath, filename);
}

void SaveGameRoom::FindTextureFilenameHiResAlphaWithPath(char* path, unsigned long slot)
{
	char picturesPath[MAX_PATH];
	char filename[SAVE_GAME_ROOM_PICTURE_FILENAME_SIZE];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameHiResAlpha(filename, slot);
	sprintf(path, "%s\\%s", picturesPath, filename);
}

void SaveGameRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long slot)
{
	char picturesPath[MAX_PATH];
	char filename[SAVE_GAME_ROOM_PICTURE_FILENAME_SIZE];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameLoRes(filename, slot);
	sprintf(path, "%s\\%s", picturesPath, filename);
}

void SaveGameRoom::FindTextureFilenameTemporaryWithPath(char* path)
{
	char picturesPath[MAX_PATH];
	char filename[SAVE_GAME_ROOM_PICTURE_FILENAME_SIZE];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameTemporary(filename);
	sprintf(path, "%s\\%s", picturesPath, filename);
}

bool32_t SaveGameRoom::SaveGamePictureSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		if (GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 && PictureRoomBase::HiResPictureShown)
		{
			if (HasPictureIndexGotAChallenge(slot))
			{
				SaveGameLoadButtonSet(data, slot);
				return true;
			}
			if (slot < SAVE_GAME_ROOM_LAST_NORMAL_SLOT && !GGame::g_game->GameOverStarted)
			{
				SaveGameSaveButtonSet(data, slot);
				return true;
			}
		}
		else
		{
			GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, 0.0f, 0.0f, 20.0f);
			PictureRoomBase::HiResPicture = slot;
			PictureRoomBase::HiResPictureShown = true;
			MakeHiResPicture(slot);
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		if (!GGame::g_game->path_creator.CheckSaveGamePaths())
		{
			GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
		}
		CurrentSlot = slot;
		CurrentSlotUsed = false;
		for (unsigned long i = 0; i < SaveGames.count; i++)
		{
			TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
			if (saveGame->Slot % 100 == slot)
			{
				CurrentSlotUsed = true;
				ComfirmForSaveGame();
				CurrentSaveGame = saveGame;
			}
		}
		if (!CurrentSlotUsed)
		{
			ShowSaveGameDialog();
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButtonGet(CallbackData& data, unsigned long slot)
{
	if (GGame::g_game->GameOverStarted)
	{
		data.Visible = false;
		return true;
	}
	if (slot > SAVE_GAME_ROOM_LAST_NORMAL_SLOT - 1)
	{
		data.Visible = false;
		return true;
	}
	if (CurrentRoom == TEMPLE_ROOM_COUNT &&
	    GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME]->camera->ZoomProgress == 1.0 &&
	    PictureRoomBase::HiResPictureShown)
	{
		data.Visible = true;
	}
	else
	{
		data.Visible = false;
	}
	if (data.Highlighted)
	{
		ToolTipActive = true;
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_42;
		TempleRoom::ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameLoadButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		CurrentSlot = slot;
		for (unsigned long i = 0; i < SaveGames.count; i++)
		{
			if (SaveGames.GetAtPosition(i)->Slot % 100 == slot)
			{
				ComfirmForLoadGame();
			}
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameLoadButtonGet(CallbackData& data, unsigned long slot)
{
	data.Material = NULL;
	data.Visible = false;
	for (unsigned long i = 0; i < SaveGames.count; i++)
	{
		if (SaveGames.GetAtPosition(i)->Slot % 100 == slot)
		{
			if (GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME]->camera->ZoomProgress == 1.0 &&
			    PictureRoomBase::HiResPictureShown)
			{
				data.Visible = true;
			}
		}
	}
	if (data.Highlighted)
	{
		ToolTipActive = true;
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_43;
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameDeleteButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		CurrentSlot = slot;
		return ComfirmForDeleteGame();
	}
	return false;
}

bool32_t SaveGameRoom::SaveGameDeleteButtonGet(CallbackData& data, unsigned long slot)
{
	data.Material = NULL;
	data.Visible = false;
	for (unsigned long i = 0; i < SaveGames.count; i++)
	{
		if (SaveGames.GetAtPosition(i)->Slot % 100 == slot)
		{
			if (GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME]->camera->ZoomProgress == 1.0 &&
			    PictureRoomBase::HiResPictureShown)
			{
				data.Visible = true;
			}
		}
	}
	if (data.Highlighted)
	{
		ToolTipActive = true;
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_44;
		TempleRoom::ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
	return true;
}

#define SAVE_GAME_ROOM_CALLBACK(button, direction, number)                                                             \
	static bool32_t SaveGame##button##number##direction(CallbackData& data)                                            \
	{                                                                                                                  \
		return SaveGameRoom::SaveGame##button##direction(data, number - 1);                                            \
	}

#define SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, number)                                                        \
	static bool32_t SaveGame##button##number##direction(CallbackData& data)                                            \
	{                                                                                                                  \
		SaveGameRoom::SaveGame##button##direction(data, number - 1);                                                   \
		return true;                                                                                                   \
	}

#define SAVE_GAME_ROOM_CALLBACKS(button, direction)                                                                    \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 1)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 2)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 3)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 4)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 5)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 6)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 7)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 8)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 9)                                                                      \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 10)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 11)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 12)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 13)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 14)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 15)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 16)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 17)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 18)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 19)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 20)                                                                     \
	SAVE_GAME_ROOM_CALLBACK(button, direction, 21)

#define SAVE_GAME_ROOM_CALLBACKS_TRUE(button, direction)                                                               \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 1)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 2)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 3)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 4)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 5)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 6)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 7)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 8)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 9)                                                                 \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 10)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 11)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 12)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 13)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 14)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 15)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 16)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 17)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 18)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 19)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 20)                                                                \
	SAVE_GAME_ROOM_CALLBACK_TRUE(button, direction, 21)

SAVE_GAME_ROOM_CALLBACKS(Picture, Set)
SAVE_GAME_ROOM_CALLBACKS(Picture, Get)
SAVE_GAME_ROOM_CALLBACKS(SaveButton, Set)
SAVE_GAME_ROOM_CALLBACKS_TRUE(SaveButton, Get)
SAVE_GAME_ROOM_CALLBACKS(LoadButton, Set)
SAVE_GAME_ROOM_CALLBACKS(LoadButton, Get)
SAVE_GAME_ROOM_CALLBACKS(DeleteButton, Set)
SAVE_GAME_ROOM_CALLBACKS(DeleteButton, Get)

bool32_t SaveGameRoom::SaveGameScrollSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, SAVE_GAME_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	PictureRoomBase::HiResPictureShown = false;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelSaveGameRoomScrollHelp");
	}
	return true;
}

inline void UpdateSaveGameRoomScrollSound(long previous_offset)
{
	if (ScrollOffset == previous_offset)
	{
		ScrollSoundPlayed = false;
		return;
	}
	if (ScrollSoundPlayed)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % NUM_SCROLL_SQUEAKS,
	                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	ScrollSoundPlayed = true;
}

bool32_t SaveGameRoom::SaveGameScrollGet(CallbackData& data)
{
	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = ScrollOffset;
		ScrollOffset -= data.ScrollAmount;
		ScrollOffset = FindProperTextOffset(ScrollNumLines, ScrollOffset);
		if (!ScrollTextMade)
		{
			MakeScrollText(false);
		}
		UpdateSaveGameRoomScrollSound(previousOffset);
	}
	else
	{
		ScrollSoundPlayed = false;
	}
	data.Material = ScrollMaterial;
	SaveGameRoom* room = static_cast<SaveGameRoom*>(GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME]);
	if (data.Highlighted)
	{
		if (room->camera->ZoomProgress == 1.0 && !PictureRoomBase::HiResPictureShown)
		{
			SetSaveGameRoomToolTip(HELP_TEXT_TOOLTIP_SCROLL,
			                       static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN));
		}
		else if (room->camera->ZoomProgress == 0.0)
		{
			SetSaveGameRoomToolTip(HELP_TEXT_TOOLTIP_114, KEYALIGN_ANCHOR_LEFT);
		}
	}
	else if (room->camera->State == INNER_CAMERA_STATE_FOCUSED && room->camera->ZoomProgress == 1.0 &&
	         !PictureRoomBase::HiResPictureShown && !ScrollToolTipSuppressed)
	{
		SetSaveGameRoomToolTip(HELP_TEXT_TOOLTIP_ZOOM_OUT, KEYALIGN_ANCHOR_LEFT);
	}
	return true;
}

bool32_t SaveGameRoom::CreateSaveGameFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

void SaveGameRoom::FindPictureAndUVHiRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path)
{
	u0 = 0.0;
	v0 = (slot & 1) * 0.5;
	u1 = u0 + 1.0;
	v1 = v0 + 0.5;
	FindTextureFilenameHiResWithPath(path, slot >> 1);
}

void SaveGameRoom::MakeHiResPicture(unsigned long slot)
{
	char path[MAX_PATH];
	DestroyHiResPicture();
	FindTextureFilenameHiResWithPath(path, slot >> 1);
	HiResTexture = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	HiResMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, HiResTexture);
}

void SaveGameRoom::FindPictureAndUVLoRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path)
{
	unsigned long index = slot & 7;
	u0 = (index & 1) * 0.5;
	v0 = (index >> 1) * 0.25;
	u1 = u0 + 0.5;
	v1 = v0 + 0.25;
	FindTextureFilenameLoResWithPath(path, slot >> 3);
}

LH3DMaterial* SaveGameRoom::FindPictureAndUV(unsigned long slot, float& u0, float& v0, float& u1, float& v1)
{
	if (slot == HiResPicture)
	{
		u0 = 0.0;
		v0 = (slot & 1) * 0.5;
		u1 = u0 + 1.0;
		v1 = v0 + 0.5;
		return HiResMaterial;
	}
	unsigned long index = slot & 7;
	u0 = (index & 1) * 0.5;
	v0 = (index >> 1) * 0.25;
	u1 = u0 + 0.5;
	v1 = v0 + 0.25;
	return PictureMaterials[slot >> 3];
}

void SaveGameRoom::InitPictureTextures()
{
	char path[MAX_PATH];
	for (unsigned long i = 0; i < PICTURE_ROOM_NUM_PICTURES; i++)
	{
		FindTextureFilenameLoResWithPath(path, i);
		PictureTextures[i] = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		PictureMaterials[i] = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
		                                                 PictureTextures[i]);
	}
}

void SaveGameRoom::ReloadPictureTextures()
{
	for (LH3DMaterial** material = PictureMaterials; material < PictureMaterials + PICTURE_ROOM_NUM_PICTURES;
	     material++)
	{
		LH3DTexture* texture = (*material)->texture;
		if (texture->GetType() == LH3D_TEXTURE_TYPE_NAMED || texture->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			texture->ReloadPending = true;
		}
	}
}

void SaveGameRoom::DestroyPictureTextures()
{
	for (unsigned long i = 0; i < PICTURE_ROOM_NUM_PICTURES; i++)
	{
		if (PictureTextures[i] != NULL)
		{
			PictureTextures[i]->Release();
			PictureTextures[i] = NULL;
		}
		if (PictureMaterials[i] != NULL)
		{
			PictureMaterials[i]->texture = NULL;
			PictureMaterials[i] = NULL;
		}
	}
}

bool32_t SaveGameRoom::SaveGameInfo(char* path, TempleSaveGame* save_game)
{
	char             filename[MAX_PATH];
	wchar_t          dateAndTime[64];
	wchar_t          name[64];
	LHReleasedOSFile file;
	unsigned long    slot;
	unsigned int     done;
	sprintf(filename, "%s\\SaveGame.inf", path);
	if (file.Open(filename, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	slot = save_game->Slot % 100;
	file.Write(&slot, sizeof(slot), &done);
	wcscpy(dateAndTime, save_game->DateAndTime);
	file.Write(dateAndTime, sizeof(dateAndTime), &done);
	wcscpy(name, save_game->Name);
	file.Write(name, sizeof(name), &done);
	file.Close();
	return true;
}

bool32_t SaveGameRoom::LoadGameInfo(char* path, TempleSaveGame* save_game, long slot)
{
	char             filename[MAX_PATH];
	wchar_t          dateAndTime[64];
	wchar_t          name[64];
	LHReleasedOSFile file;
	unsigned long    savedSlot;
	unsigned int     done;
	sprintf(filename, "%s\\%d.sav", path, slot);
	if (file.Open(filename, LH_FILE_READ_WRITE) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	file.Close();
	sprintf(filename, "%s\\SaveGame.inf", path);
	if (file.Open(filename, LH_FILE_READ_WRITE) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	file.Read(&savedSlot, sizeof(savedSlot), &done);
	save_game->Slot = savedSlot;
	file.Read(dateAndTime, sizeof(dateAndTime), &done);
	wcscpy(save_game->DateAndTime, dateAndTime);
	file.Read(name, sizeof(name), &done);
	wcscpy(save_game->Name, name);
	file.Close();
	return true;
}

bool32_t SaveGameRoom::ComfirmForLoadGame()
{
	GGame::RequestorBox->Callback = LoadGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_LOADREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

bool32_t SaveGameRoom::ComfirmForSaveGame()
{
	GGame::RequestorBox->Callback = SaveGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

bool32_t SaveGameRoom::ComfirmForDeleteGame()
{
	GGame::RequestorBox->Callback = DeleteGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_DELETEREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

void SaveGameRoom::ShowSaveGameDialog()
{
	GGame::g_game->dialog_box_save_message->Show();
}

void __stdcall SaveGameRoom::SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			DialogBoxBase::RestoreSetupBox();
			ShowSaveGameDialog();
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

void __stdcall SaveGameRoom::DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			DialogBoxBase::RestoreSetupBox();
			DeleteGame();
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

bool32_t SaveGameRoom::IsAvailable()
{
	if (CurrentRoom == TEMPLE_ROOM_SAVE_GAME)
	{
		return true;
	}
	return !GGame::g_game->IsMultiplayerGame() && WorldRoom::RoomsAvailable;
}

void SaveGameRoom::Clear()
{
	SaveGames.head = NULL;
	memset(ScrollText, 0, sizeof(ScrollText));
	memset(SaveGameName, 0, sizeof(SaveGameName));
	memset(ToolTipSlotName, 0, sizeof(SaveGameName));
	SaveGames.count = 0;
	ScrollTexture = NULL;
	ScrollMaterial = NULL;
	ScrollOffset = 0;
	ScrollNumLines = 0;
	CurrentSlotUsed = false;
	CurrentSaveGame = NULL;
	ToolTipActive = false;
	ScrollSubMesh = NULL;
	ScrollTextMade = false;
	ScrollToolTipSuppressed = false;
	SavePictureTexture = NULL;
	SavePictureMaterial = NULL;
}

void SaveGameRoom::OnEnterRoom()
{
	TempleRoom::OnEnterRoom();
	DestroyPictureTextures();
	InitPictureTextures();
	DestroyHiResPicture();
	HiResPicture = PICTURE_ROOM_NO_PICTURE;
	HiResPictureShown = false;
}

bool32_t SaveGameRoom::HasPictureIndexGotAChallenge(unsigned long slot)
{
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGames.head.Get(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Slot == slot)
		{
			return true;
		}
	}
	return false;
}

#define SAVE_GAME_ROOM_CALLBACK_ENTRIES(button, direction)                                                             \
	SaveGame##button##1##direction, SaveGame##button##2##direction, SaveGame##button##3##direction,                    \
		SaveGame##button##4##direction, SaveGame##button##5##direction, SaveGame##button##6##direction,                \
		SaveGame##button##7##direction, SaveGame##button##8##direction, SaveGame##button##9##direction,                \
		SaveGame##button##10##direction, SaveGame##button##11##direction, SaveGame##button##12##direction,             \
		SaveGame##button##13##direction, SaveGame##button##14##direction, SaveGame##button##15##direction,             \
		SaveGame##button##16##direction, SaveGame##button##17##direction, SaveGame##button##18##direction,             \
		SaveGame##button##19##direction, SaveGame##button##20##direction, SaveGame##button##21##direction,

bool32_t (*SaveGameRoom::ControlSetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	SAVE_GAME_ROOM_CALLBACK_ENTRIES(Picture, Set) SAVE_GAME_ROOM_CALLBACK_ENTRIES(SaveButton, Set)
		SAVE_GAME_ROOM_CALLBACK_ENTRIES(LoadButton, Set) SAVE_GAME_ROOM_CALLBACK_ENTRIES(DeleteButton, Set)
			SaveGameRoom::SaveGameScrollSet,
};

bool32_t (*SaveGameRoom::ControlGetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	SAVE_GAME_ROOM_CALLBACK_ENTRIES(Picture, Get) SAVE_GAME_ROOM_CALLBACK_ENTRIES(SaveButton, Get)
		SAVE_GAME_ROOM_CALLBACK_ENTRIES(LoadButton, Get) SAVE_GAME_ROOM_CALLBACK_ENTRIES(DeleteButton, Get)
			SaveGameRoom::SaveGameScrollGet,
};

ControlDescriptionData SaveGameRoom::Controls[SAVE_GAME_ROOM_CONTROL_COUNT] = {
	{"LH_PICTURE_savegame_01"}, {"LH_PICTURE_SAVEGAME_02"}, {"LH_PICTURE_SAVEGAME_03"}, {"LH_PICTURE_SAVEGAME_04"},
	{"LH_PICTURE_SAVEGAME_05"}, {"LH_PICTURE_SAVEGAME_06"}, {"LH_PICTURE_SAVEGAME_07"}, {"LH_PICTURE_SAVEGAME_08"},
	{"LH_PICTURE_SAVEGAME_09"}, {"LH_PICTURE_SAVEGAME_10"}, {"LH_PICTURE_SAVEGAME_11"}, {"LH_PICTURE_SAVEGAME_12"},
	{"LH_PICTURE_SAVEGAME_13"}, {"LH_PICTURE_SAVEGAME_14"}, {"LH_PICTURE_SAVEGAME_15"}, {"LH_PICTURE_SAVEGAME_16"},
	{"LH_PICTURE_SAVEGAME_17"}, {"LH_PICTURE_SAVEGAME_18"}, {"LH_PICTURE_SAVEGAME_19"}, {"LH_PICTURE_SAVEGAME_20"},
	{"LH_PICTURE_SAVEGAME_21"}, {"LH_BUTTON_SAVE00"},       {"LH_BUTTON_SAVE01"},       {"LH_BUTTON_SAVE02"},
	{"LH_BUTTON_SAVE03"},       {"LH_BUTTON_SAVE04"},       {"LH_BUTTON_SAVE05"},       {"LH_BUTTON_SAVE06"},
	{"LH_BUTTON_SAVE07"},       {"LH_BUTTON_SAVE08"},       {"LH_BUTTON_SAVE09"},       {"LH_BUTTON_SAVE10"},
	{"LH_BUTTON_SAVE11"},       {"LH_BUTTON_SAVE12"},       {"LH_BUTTON_SAVE13"},       {"LH_BUTTON_SAVE14"},
	{"LH_BUTTON_SAVE15"},       {"LH_BUTTON_SAVE16"},       {"LH_BUTTON_SAVE17"},       {"LH_BUTTON_SAVE18"},
	{"LH_BUTTON_SAVE19"},       {"LH_BUTTON_SAVE20"},       {"LH_BUTTON_LOAD00"},       {"LH_BUTTON_LOAD01"},
	{"LH_BUTTON_LOAD02"},       {"LH_BUTTON_LOAD03"},       {"LH_BUTTON_LOAD04"},       {"LH_BUTTON_LOAD05"},
	{"LH_BUTTON_LOAD06"},       {"LH_BUTTON_LOAD07"},       {"LH_BUTTON_LOAD08"},       {"LH_BUTTON_LOAD09"},
	{"LH_BUTTON_LOAD10"},       {"LH_BUTTON_LOAD11"},       {"LH_BUTTON_LOAD12"},       {"LH_BUTTON_LOAD13"},
	{"LH_BUTTON_LOAD14"},       {"LH_BUTTON_LOAD15"},       {"LH_BUTTON_LOAD16"},       {"LH_BUTTON_LOAD17"},
	{"LH_BUTTON_LOAD18"},       {"LH_BUTTON_LOAD19"},       {"LH_BUTTON_LOAD20"},       {"LH_BUTTON_DELETE00"},
	{"LH_BUTTON_DELETE01"},     {"LH_BUTTON_DELETE02"},     {"LH_BUTTON_DELETE03"},     {"LH_BUTTON_DELETE04"},
	{"LH_BUTTON_DELETE05"},     {"LH_BUTTON_DELETE06"},     {"LH_BUTTON_DELETE07"},     {"LH_BUTTON_DELETE08"},
	{"LH_BUTTON_DELETE09"},     {"LH_BUTTON_DELETE10"},     {"LH_BUTTON_DELETE11"},     {"LH_BUTTON_DELETE12"},
	{"LH_BUTTON_DELETE13"},     {"LH_BUTTON_DELETE14"},     {"LH_BUTTON_DELETE15"},     {"LH_BUTTON_DELETE16"},
	{"LH_BUTTON_DELETE17"},     {"LH_BUTTON_DELETE18"},     {"LH_BUTTON_DELETE19"},     {"LH_BUTTON_DELETE20"},
	{"LH_Scroll_Savegame"},
};
