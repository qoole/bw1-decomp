#include "Global.h"
#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For strcpy */
#include <windows.h> /* For GetCurrentDirectoryA, MessageBeep */
#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_delta_time */
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h> /* For LHResetFPU */
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For NEW */
#include "Audio.h"
#include "Game.h"
#include "Player.h"

GGlobal::GGlobal()
{
	GetCurrentDirectoryA(sizeof(CurrentDirectory), CurrentDirectory);
	ReactionsEnabled = true;
	CreatureUpdatesEnabled = true;
	CreatureBodyUpdatesEnabled = true;
	CreatureProcessingEnabled = true;
	CreatureLookingEnabled = true;
	CreatureTimePassingEnabled = true;
	RandomiseCreatureMinds = true;
	LoadNewCreature = true;
	field_0x2d2dc = true;
	EditorMode = false;
	Editor = NULL;
	field_0x2d2d4 = false;
	ShowCreatureFailureReasons = false;
	CreatureSpellsNeedPlayerMagic = false;
	field_0x2d2dc = true;
}

void GGlobal::SetEditor(Prss* editor)
{
	if (Editor == NULL)
	{
		EditorMode = true;
		Editor = editor;
	}
}

void GGlobal::CloseAudio()
{
	if (audio != NULL)
	{
		audio->ToBeDeleted(false);
	}
	audio = NULL;
}

void GGlobal::InitialiseAudio()
{
	audio = NEW(46) GAudio();
	LHResetFPU();
}

void GGlobal::AddPlayerTextMessage(long player, char* text)
{
	int i;
	for (i = 0; i < PLAYER_TEXT_MESSAGE_COUNT; i++)
	{
		if (Messages[i].Text[0] == '\0')
		{
			break;
		}
	}
	if (i == PLAYER_TEXT_MESSAGE_COUNT)
	{
		ShuntMessages();
		i = PLAYER_TEXT_MESSAGE_COUNT - 1;
	}
	Messages[i].Player = player;
	strcpy(Messages[i].Text, text);
	Messages[i].Time = 12000;
	MessageBeep(0xffffffff);
}

void GGlobal::ShuntMessages()
{
	int i;
	for (i = 0; i < PLAYER_TEXT_MESSAGE_COUNT - 1; i++)
	{
		if (Messages[i + 1].Text[0] == '\0')
		{
			break;
		}
		Messages[i] = Messages[i + 1];
	}
	Messages[i].Text[0] = '\0';
}

void GGlobal::DisplayPlayerTextMessages()
{
	char text[0x200];
	int  height = Fonts[FONT_SIZE_SMALL].Height;
	if (Messages[0].Text[0] != '\0' && Messages[0].Time < 0)
	{
		ShuntMessages();
	}
	if (Messages[0].Text[0] == '\0')
	{
		return;
	}
	if (LHSys::GetScreen().Lock(0) == 0)
	{
		for (int i = 0; i < PLAYER_TEXT_MESSAGE_COUNT; i++)
		{
			if (Messages[i].Text[0] == '\0')
			{
				break;
			}
			int x;
			int y = i * height;
			if (Messages[i].Player != -1)
			{
				sprintf(text, "%s: ", GGame::g_game->GetPlayer(Messages[i].Player)->name);
				x = Fonts[FONT_SIZE_SMALL].Length(text);
				LH3DVideo::RectFill(0, y, x, y + height, 0);
				Fonts[FONT_SIZE_SMALL].Mess(text, 0, y, &green, &black, FONT_NO_CURSOR);
			}
			else
			{
				x = 0;
			}
			strcpy(text, Messages[i].Text);
			int length = Fonts[FONT_SIZE_SMALL].Length(text);
			LH3DVideo::RectFill(x, y, x + length, y + height, 0);
			Fonts[FONT_SIZE_SMALL].Mess(text, x, y, &white, &black, FONT_NO_CURSOR);
			Messages[i].Time -= LH3DTech::g_delta_time > 100 ? 100 : LH3DTech::g_delta_time;
		}
		LHSys::GetScreen().Unlock();
	}
}
