#include "TempleRoom.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For _stricmp, strcpy, strstr */
#include <wchar.h>  /* For wcscat, wcslen, wcsncpy */

#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_TOOLTIP_MOVE */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>   /* For struct SubMeshDrawData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For UNICODE_sprintf */
#include <LHALL/Released/Headers/LHReleasedOSFile.h>        /* For class LHReleasedOSFile */

#include "alexmfc.h"        /* For struct SetupBox */
#include "Citadel.h"        /* For class Citadel */
#include "CitadelPeople.h"  /* For class CPController */
#include "ControlHand.h"    /* For class CHand */
#include "DialogBoxBase.h"  /* For class DialogBoxBase */
#include "FrontEnd.h"       /* For class FrontEnd */
#include "Game.h"           /* For class GGame */
#include "HelpSystem.h"     /* For class HelpSystem */
#include "InnerCamera.h"    /* For struct InnerCamera */
#include "Interface.h"      /* For struct GInterface */
#include "Player.h"         /* For class GPlayer */
#include "Script.h"         /* For class GScript */
#include "SubOptionEntry.h" /* For class SubOptionEntry */
#include "Temple.h"         /* For struct Temple */

#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */

#define TEMPLE_HAND_COLOUR 0xffe0e0e0

#define SCROLL_BACKGROUND_FILE   "Data\\Textures\\ChallengeScroll.raw"
#define SCROLL_BACKGROUND_HEIGHT 256
#define SCROLL_BACKGROUND_PIXELS 0x10000
#define SCROLL_BACKGROUND_SIZE   0x30000
#define SCROLL_LINE_LENGTH       0x40

static unsigned long ScrollNumLines = 24;
unsigned long        ScrollTextSize = SCROLL_BACKGROUND_HEIGHT / ScrollNumLines;
static wchar_t       ScrollLine[SCROLL_LINE_LENGTH];
static uint8_t       ScrollBackground[SCROLL_BACKGROUND_SIZE];
static bool32_t      ScrollBackgroundLoaded;
static int           ScrollTopLine;
static int           ScrollLineCount;
static uint8_t       HighlightFrame;
static int           ScrollTextOffset;

LHPoint    TempleHandDirection;
LHPoint    TempleHandPos;
LHPoint    TempleHandUp(0.0f, 1.0f, 0.0f);
bool       TempleHandVisible;
LHPoint    SubMeshHitPoint;
int        TempleMoveButtonHeld;
int        TempleApplyButtonHeld;
int        TempleSelectedControl;
static int TempleSelectButtonHeld;

// BW1W120 0079a720
static void ResetTempleState();

void TempleRoom::InitNameScrolls(char** names, int count)
{
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (int nameIndex = 0; nameIndex < count; nameIndex++)
	{
		NameScrollSubMeshes[nameIndex] = -1;
		if (submeshNames != NULL)
		{
			for (int submeshIndex = 0; submeshIndex < (int)submeshNames->Count; submeshIndex++)
			{
				if (_stricmp(names[nameIndex], submeshNames->Names[submeshIndex].Name) == 0)
				{
					NameScrollSubMeshes[nameIndex] = submeshIndex;
					break;
				}
			}
		}
	}
}

TempleRoom::TempleRoom(const char* name)
{
	ResetTempleState();
	inner_room = NEW(118) InnerRoom;
	camera = NEW(119) InnerCamera;
	strcpy(this->name, name);
	SelectedOption = -1;
	HighlightedSubMesh = -1;
	field_0xd0 = LHPoint(0.0f, 0.0f, 0.0f);
	Options = NULL;
	NumControls = 0;
	field_0x30 = 0;
	EngineInitialised = false;
	field_0xdc = 0;
	ControlDrawData = NULL;
	field_0x38 = 1;
	camera->State = 2;
	MouseState = TEMPLE_ROOM_MOUSE_STATE_NONE;
	field_0xe4 = 60.0f;
	field_0xe8 = 200.0f;
}

void TempleRoom::InitEngine() {}

TempleRoom::~TempleRoom()
{
	delete inner_room;
	delete camera;
	ReleaseOptions();
}

void TempleRoom::InitEngine(char* mesh_name, char* floor_mesh_name, char* lights_name, char* camera_name)
{
	LHReleasedOSFile file;
	if (!EngineInitialised)
	{
		EngineInitialised = true;
		inner_room->InitMesh(LHPoint(0.0f, 0.0f, 0.0f), mesh_name, floor_mesh_name);
		inner_room->InitLights(lights_name);
		camera->Init(camera_name);
		if (!ScrollBackgroundLoaded)
		{
			file.Open(SCROLL_BACKGROUND_FILE, LH_FILE_READ_ONLY);
			file.Read(ScrollBackground, SCROLL_BACKGROUND_SIZE, NULL);
			file.Close();
			ScrollBackgroundLoaded = true;
		}
		TempleMoveButtonHeld = 0;
		TempleApplyButtonHeld = 0;
		TempleSelectButtonHeld = 0;
	}
}

void TempleRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		EngineInitialised = false;
		inner_room->CloseLights();
		inner_room->CloseMesh();
		camera->Close();
	}
}

bool32_t TempleRoom::LoadOptionData(char* file_name, unsigned long count, int (**set_callbacks)(CallbackData&),
                                    int (**get_callbacks)(CallbackData&), ControlDescriptionData* controls)
{
	LH3DMesh*        mesh = LH3DMesh::CreateFromHD(file_name, false);
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(mesh->GetNameData());
	Options = NEW(222) SubOptionEntry* [count];
	for (unsigned long controlIndex = 0; controlIndex < count; controlIndex++)
	{
		char* controlName = controls[controlIndex].Name;
		if (strstr(controlName, "LH_Button") || strstr(controlName, "LH_Buttom") || strstr(controlName, "LH_BUTTON"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(232) SubOptionEntryButton(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
		else if (strstr(controlName, "LH_CheckBox"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			if (strstr(controlName, "_Unchecked"))
			{
				Options[controlIndex] = NEW(244)
					SubOptionEntryCheckBoxUnChecked(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
			}
			else if (strstr(controlName, "_Checked"))
			{
				Options[controlIndex] = NEW(248)
					SubOptionEntryCheckBoxChecked(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
			}
			else
			{
				Options[controlIndex] = NULL;
			}
		}
		else if (strstr(controlName, "LH_Slider"))
		{
			char partName[0x40];
			sprintf(partName, "%s%s", controlName, "Track");
			int trackSubMesh = GetSubMeshIndex(submeshNames, partName);
			sprintf(partName, "%s%s", controlName, "Thumb");
			int thumbSubMesh = GetSubMeshIndex(submeshNames, partName);
			Options[controlIndex] = NEW(268) SubOptionEntrySlider(
				set_callbacks[controlIndex], get_callbacks[controlIndex], trackSubMesh, thumbSubMesh);
		}
		else if (strstr(controlName, "LH_Picture") || strstr(controlName, "LH_PICTURE"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(276) SubOptionEntryPicture(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
		else if (strstr(controlName, "LH_Scroll") || strstr(controlName, "LH_SCROLL"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(284) SubOptionEntryScroll(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
		else if (strstr(controlName, "LH_Text"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(292) SubOptionEntryText(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
		else if (strstr(controlName, "LH_ListBox"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(300) SubOptionEntryListBox(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
		else if (strstr(controlName, "LH_FRAME"))
		{
			int subMesh = GetSubMeshIndex(submeshNames, controlName);
			Options[controlIndex] =
				NEW(308) SubOptionEntryFrame(set_callbacks[controlIndex], get_callbacks[controlIndex], subMesh);
		}
	}
	NumControls = count;
	ControlDrawData = NEW(326) SubMeshDrawData[count];
	bool32_t sorted;
	do
	{
		sorted = true;
		for (unsigned long optionIndex = 0; optionIndex < NumControls - 1; optionIndex++)
		{
			SubOptionEntry* option = Options[optionIndex];
			SubOptionEntry* nextOption = Options[optionIndex + 1];
			if (option->SubMesh > nextOption->SubMesh)
			{
				Options[optionIndex] = nextOption;
				Options[optionIndex + 1] = option;
				sorted = false;
			}
		}
	} while (!sorted);
	mesh->Release();
	return true;
}

void TempleRoom::ReleaseOptions()
{
	for (unsigned long optionIndex = 0; optionIndex < NumControls; optionIndex++)
	{
		if (Options[optionIndex] != NULL)
		{
			delete Options[optionIndex];
		}
	}
	delete Options;
	delete ControlDrawData;
}

int TempleRoom::GetSubMeshIndex(SubmeshNameData* names, char* name)
{
	char          errorText[0x80];
	unsigned long nameIndex = 0;
	while (nameIndex < names->Count)
	{
		if (_stricmp(names->Names[nameIndex].Name, name) == 0)
		{
			return nameIndex;
		}
		nameIndex++;
	}
	sprintf(errorText, "Paul - could not find option %s in temple room file.", name);
	return 0;
}

void TempleRoom::StartFadeToOutsideWorld()
{
	Temple::FadeColour = 0xffffff;
	Temple::FadeTarget = 1.0f;
	Temple::FadeLevel = 0.0f;
	Temple::FadeCount = 0;
}

static wchar_t* ExtractScrollLine(wchar_t* text)
{
	for (unsigned long charIndex = 0; charIndex < SCROLL_LINE_LENGTH; charIndex++)
	{
		if (text[charIndex] == L'<')
		{
			if (text[charIndex + 1] == L'E')
			{
				wcsncpy(ScrollLine, text, charIndex);
				return NULL;
			}
			if (text[charIndex + 1] == L'N')
			{
				wcsncpy(ScrollLine, text, charIndex);
				ScrollLineCount++;
				return text + charIndex + 3;
			}
		}
	}
	return NULL;
}

void TempleRoom::Update()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	HighlightFrame++;
	if (HighlightFrame > 0x20)
	{
		HighlightFrame = 0;
	}
	if (HighlightFadeTime > 0.0f)
	{
		HighlightFadeTime -= LH3DTech::g_delta_time;
		if (HighlightFadeTime < 0.0f)
		{
			HighlightFadeTime = 0.0f;
		}
	}
}

void TempleRoom::DrawHand()
{
	if (!TempleHandVisible || Temple::MultiplayerCitadel)
	{
		return;
	}
	GInterface* gameInterface = GGame::g_game->MyInterface();
	CHand*      hand = gameInterface->hand.Get();
	if (hand && !FrontEnd::CursorOn && !(LHSys::TheSystem.mouse.ImageMode & 2))
	{
		hand->PrepareForDrawing();
		hand->DynamicShadow->SetColorSpecular(TEMPLE_HAND_COLOUR, 0);
		hand->Draw();
	}
	TempleHandVisible = false;
}

void TempleRoom::PreToolTipProcess() {}

void TempleRoom::PostToolTipProcess()
{
	if (camera->State == 0 || camera->State == 3)
	{
		ToolTipAction = BINDABLE_ACTION_NONE;
		ToolTipText = 0;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void TempleRoom::PreDraw()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	for (unsigned long optionIndex = 0; optionIndex < NumControls; optionIndex++)
	{
		SubOptionEntry* option = Options[optionIndex];
		bool32_t        highlighted = HighlightedSubMesh == option->SubMesh;
		bool32_t        selected = SelectedOption == optionIndex;
		option->GetSubMeshData(ControlDrawData[optionIndex], selected, highlighted);
	}
}

void TempleRoom::Draw()
{
	HoveredSubMesh = inner_room->Draw(false, ControlDrawData, NumControls);
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	SubmeshName*     hoveredName = &submeshNames->Names[HoveredSubMesh];
	SubMeshHitPoint = LH3DMesh::g_local_point;
	SubMeshHitPoint.x = (SubMeshHitPoint.x - hoveredName->BoxMin.x) / (hoveredName->BoxMax.x - hoveredName->BoxMin.x);
	SubMeshHitPoint.y = (SubMeshHitPoint.y - hoveredName->BoxMin.y) / (hoveredName->BoxMax.y - hoveredName->BoxMin.y);
	SubMeshHitPoint.z = (SubMeshHitPoint.z - hoveredName->BoxMin.z) / (hoveredName->BoxMax.z - hoveredName->BoxMin.z);
	if (MouseState == TEMPLE_ROOM_MOUSE_STATE_NONE)
	{
		if (HighlightedSubMesh != HoveredSubMesh)
		{
			HighlightFadeTime = 500.0f;
		}
		HighlightedSubMesh = HoveredSubMesh;
	}
	field_0xd0 = LH3DMesh::g_local_point;
	TempleHandPos = LH3DMesh::g_world_point;
	LHCoord mouse = LHSys::TheSystem.mouse.Pos();
	float   rayParam1;
	float   rayParam2;
	float   rayParam3;
	bool    rayHit;
	LHPoint rayPoint;
	if (camera->RayCast(mouse.x, mouse.y, inner_room, &rayParam1, &rayParam2, &rayParam3, &rayHit, &rayPoint) && rayHit)
	{
		TempleHandPos = rayPoint;
		TempleHandUp = camera->SurfaceNormal;
	}
	TempleHandDirection = TempleHandPos;
	DrawAdditional(false);
	inner_room->DrawGlow(false);
}

void TempleRoom::DrawAdditional(bool reflection)
{
	Citadel* citadel = GGame::g_game->MyPlayer()->citadel.Get();
	if (LH3DLevelOfDetail::g_citadellod.People && TempleHandVisible && citadel && citadel->People)
	{
		citadel->People->Draw(reflection);
		InnerRoom::SetDoorMatrices();
	}
}

void TempleRoom::TriggerIntroCamera(bool param_1, Zoomer3d* param_2, Zoomer3d* param_3)
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	camera->TriggerIntro(param_1, param_2, param_3);
}

void TempleRoom::ResetScrollTexture(LH3DTexture* texture, unsigned long offset)
{
	uint16_t*     image = texture->GetSRamTex()->Lock256x256(false);
	unsigned long firstPixel = (offset & 0xff) << 8;
	unsigned long numPixels = SCROLL_BACKGROUND_PIXELS - firstPixel;
	uint8_t*      source = &ScrollBackground[firstPixel * 3];
	uint16_t*     dest = image;
	while (source < ScrollBackground + sizeof(ScrollBackground))
	{
		uint16_t red = *source++;
		uint16_t green = *source++;
		uint8_t  blue = *source++;
		*dest++ = (((red & 0xfff0) | 0xff00) << 4) | (green & 0xfff0) | (blue >> 4);
	}
	if (firstPixel > 0)
	{
		source = ScrollBackground;
		dest = image + numPixels;
		for (unsigned long pixelIndex = firstPixel; pixelIndex > 0; pixelIndex--)
		{
			uint16_t red = *source++;
			uint16_t green = *source++;
			uint8_t  blue = *source++;
			*dest++ = (((red & 0xfff0) | 0xff00) << 4) | (green & 0xfff0) | (blue >> 4);
		}
	}
	texture->GetSRamTex()->UnlockLock256x256();
}

bool32_t TempleRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	int hoveredOption;
	field_0xdc = 0;
	if (MouseState == TEMPLE_ROOM_MOUSE_STATE_NONE)
	{
		for (unsigned long optionIndex = 0; optionIndex < NumControls; optionIndex++)
		{
			if (Options[optionIndex]->SubMesh == HighlightedSubMesh)
			{
				field_0xdc = 1;
				hoveredOption = optionIndex;
			}
		}
	}
	else if (MouseState == TEMPLE_ROOM_MOUSE_STATE_OPTION)
	{
		Options[TempleSelectedControl]->UpdateMouse(coord, message, HighlightedSubMesh == HoveredSubMesh);
	}
	bool wantsMouse = false;
	if (SetupBox::GetCurrentActiveBox() && DialogBoxBase::LastShown &&
	    DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
	{
		wantsMouse = DialogBoxBase::LastShown->WantsMouseControl();
	}
	SetupBox::Showing = wantsMouse;
	bool32_t dialogActive;
	if (wantsMouse && SetupBox::GetCurrentActiveBox())
	{
		dialogActive = true;
	}
	else
	{
		dialogActive = false;
	}
	HelpSystem* helpSystem = GGame::g_game->help_system;
	if (helpSystem)
	{
		if (helpSystem->WideScreen)
		{
			dialogActive = true;
		}
		if (dialogActive)
		{
			TempleMoveButtonHeld = 0;
			TempleApplyButtonHeld = 0;
			MouseState = TEMPLE_ROOM_MOUSE_STATE_NONE;
		}
		else
		{
			int buttonHeld = 0;
			switch (message)
			{
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
			case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
				buttonHeld = 1;
				break;
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
			case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
				TempleMoveButtonHeld = 0;
				MouseState = TEMPLE_ROOM_MOUSE_STATE_NONE;
				break;
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_DOUBLE_CLICK:
				buttonHeld = 2;
				break;
			}
			if (buttonHeld)
			{
				TempleMoveButtonHeld = buttonHeld;
				if (field_0xdc)
				{
					if (Options[hoveredOption]->field_0xc)
					{
						MouseState = (TEMPLE_ROOM_MOUSE_STATE)buttonHeld;
						TempleSelectedControl = hoveredOption;
						Options[hoveredOption]->UpdateMouse(coord, message, field_0xdc);
					}
					SelectedOption = hoveredOption;
				}
				else
				{
					MouseState = TEMPLE_ROOM_MOUSE_STATE_CAMERA;
				}
			}
		}
	}
	camera->Update(inner_room, (float)LH3DTech::g_delta_time * 0.001f, dialogActive ? 0 : TempleMoveButtonHeld,
	               dialogActive ? 0 : TempleApplyButtonHeld, coord, MouseState == TEMPLE_ROOM_MOUSE_STATE_CAMERA);
	return true;
}

uint32_t TempleRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	if (SelectedOption != -1)
	{
		return Options[SelectedOption]->UpdateKeyboard(key, modifiers);
	}
	return 0;
}

void TempleRoom::SetCameraToLookAtSubMesh(uint32_t sub_mesh, float pitch, float yaw, float roll)
{
	camera->FocusOnSubMesh(inner_room->Mesh, sub_mesh, pitch, yaw, roll);
}

void TempleRoom::ClearText(wchar_t* text)
{
	UNICODE_sprintf(text, L"%s", L"");
}

void TempleRoom::EndText(wchar_t* text)
{
	if (text)
	{
		wcscat(text, L"<E>");
	}
}

void TempleRoom::AddNewLine(wchar_t* text)
{
	if (wcslen(text) + wcslen(L"<N>") < 7000)
	{
		if (text)
		{
			wcscat(text, L"<N>");
		}
	}
}

void TempleRoom::InitCommon()
{
	ScrollFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
}

void TempleRoom::DestroyCommon()
{
	ScrollFont = NULL;
}

long TempleRoom::FindProperTextOffset(unsigned long num_lines, long offset)
{
	if (offset < 0)
	{
		offset = 0;
	}
	unsigned long visibleHeight = ScrollNumLines * ScrollTextSize;
	unsigned long maxOffset = visibleHeight > num_lines ? 0 : num_lines - visibleHeight;
	if (offset > (long)maxOffset)
	{
		offset = maxOffset;
	}
	return offset;
}

static void ResetTempleState()
{
	memset(ScrollBackground, 0, sizeof(ScrollBackground));
	memset(ScrollLine, 0, sizeof(ScrollLine));
	ScrollNumLines = 24;
	ScrollTextSize = 10;
	ScrollBackgroundLoaded = false;
	ScrollTopLine = 0;
	ScrollLineCount = 0;
	HighlightFrame = 0;
	TempleRoom::HighlightFadeTime = 0.0f;
	SubMeshHitPoint.x = 0.0f;
	SubMeshHitPoint.y = 0.0f;
	TempleRoom::ScrollFont = NULL;
	ScrollTextOffset = 0;
	TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
	TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_05;
	TempleRoom::ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	TempleMoveButtonHeld = 0;
	TempleApplyButtonHeld = 0;
	TempleSelectButtonHeld = 0;
	TempleSelectedControl = 0;
	TempleHandDirection.Set(0.0f, 0.0f, 0.0f);
	TempleHandPos.Set(0.0f, 0.0f, 0.0f);
	TempleHandUp.Set(0.0f, 1.0f, 0.0f);
	TempleHandVisible = false;
}

void TempleRoom::OnEnterRoom()
{
	GScript::StopHelpScripts();
	HelpSystem* helpSystem = GGame::g_game->help_system;
	if (helpSystem && !GGame::g_game->temple->HelpSuppressed && helpSystem->HelpSystemOn && helpSystem->HelpLevel &&
	    HelpScriptName[0])
	{
		Temple::StartTempleScript(HelpScriptName);
	}
}
