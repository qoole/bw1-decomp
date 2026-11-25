#include "HelpSystem.h"

#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For IsObjectOnScreen */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "Bubble.h"
#include "ColourConstants.h" /* For White */
#include "CreditsRoom.h"
#include "Game.h"
#include "Game3DObject.h"
#include "HelpText.h"
#include "Landscape.h"
#include "Object.h"
#include "Script.h"

static GatheringText* BubbleFont = NULL;

void HelpSystem::ProcessBubble()
{
	if (BubbleObject != NULL && BubbleObject->IsAvailable() && IsObjectOnScreen(BubbleObject->Game3dObject))
	{
		SpeechBubble->DisplayTime = HELP_SYSTEM_BUBBLE_DISPLAY_TIME;
	}
	else
	{
		BubbleObject = NULL;
	}
}

void HelpSystem::SetBubbleProperties(Object* object, unsigned long script_id, DYK_CATEGORY category)
{
	if (SpeechBubble != NULL)
	{
		if (BubbleObject != object)
		{
			BubbleText = script_id;
			if (CreditsRoom::NumNavigationDidYouKnows + CreditsRoom::NumCreatureDidYouKnows +
			        CreditsRoom::NumVillageLifeDidYouKnows + CreditsRoom::NumMiraclesDidYouKnows +
			        CreditsRoom::NumMiscDidYouKnows ==
			    0)
			{
				GGame::g_game->script->StartScriptStoppingHelpScriptsInControl("FirstDYKExplained");
			}
			CreditsRoom::AddDidYouKnow(BubbleText, category);
			BubbleObject = object;
			SpeechBubble->ScrollPos = HELP_SYSTEM_BUBBLE_SCROLL_RESET;
			SpeechBubble->TextHeight = 0.0f;
		}
		else
		{
			BubbleObject = NULL;
		}
	}
}

void HelpSystem::DrawBubble()
{
	if (BubbleObject != NULL && SpeechBubble != NULL)
	{
		if (!IsInScriptWideScreen())
		{
			LHPoint pos;
			GLandscape::ConvertMapCoordToLandscapePoint(BubbleObject->Pos, pos);
			pos.y += BubbleObject->GetHeight() * HELP_SYSTEM_BUBBLE_HEIGHT_SCALE;
			SpeechBubble->UpdateAndDraw(BubbleCallBackStub, (unsigned long)GGame::g_game->help_system, pos, NULL, 0);
		}
	}
	else
	{
		BubbleObject = NULL;
	}
}

void HelpSystem::InitBubble()
{
	BubbleFont = GatheringText::GetGameFont(GAME_FONT_NEUTRAL);
	if (SpeechBubble == NULL)
	{
		SpeechBubble = NEW(79) Bubble();
	}
	if (SpeechBubble != NULL)
	{
		SpeechBubble->Font = BubbleFont;
		SpeechBubble->SetDefaultSizes(HELP_SYSTEM_BUBBLE_WIDTH, HELP_SYSTEM_BUBBLE_HEIGHT,
		                              HELP_SYSTEM_BUBBLE_TEXT_SIZE);
	}
}

bool32_t HelpSystem::BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font)
{
	*colour = LH3DColor(0xff, 0xff, 0xff, 0xff);
	*font = GGame::g_game->help_system->SpeechBubble->Font;
	*scale = 1.0f;
	if (index == 0)
	{
		*text = HelpTextData::GetTextL(BubbleText);
		return true;
	}
	if (index == 1)
	{
		*text = L" ";
		return true;
	}
	if (index == 2)
	{
		*text = HelpTextData::GetTextL(HELP_TEXT_DYK_TITLE);
		return true;
	}
	return false;
}

bool32_t __stdcall HelpSystem::BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                                  float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return ((HelpSystem*)user)->BubbleCallBack(index, colour, text, scale, font);
	}
	return false;
}
