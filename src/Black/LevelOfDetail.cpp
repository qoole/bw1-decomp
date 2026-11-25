#include "LevelOfDetail.h"

#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DMenu.h> /* For centred_box, draw_box */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_level_of_detail */
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>   /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h> /* For RegistrySetULong */

#include "ControlHand.h"
#include "Game.h"
#include "Interface.h"
#include "SecretCreature.h" /* For BWSETUP_REGISTRY_KEY */

LevelOfDetail* LevelOfDetail::Create(Prss* parent)
{
	LevelOfDetail* levelOfDetail = NEW(36) LevelOfDetail;
	levelOfDetail->Parent = parent;
	levelOfDetail->Sub = NULL;
	levelOfDetail->Active = true;
	setfocus(levelOfDetail);
	GGame::g_game->MyInterface()->GetRenderHand()->SetEditorControl(true);
	return levelOfDetail;
}

Prss* LevelOfDetail::ProcessTurn()
{
	if (!Active)
	{
		RegistrySetULong(BWSETUP_REGISTRY_KEY, "LevelOfDetail",
		                 FloatToInt(LH3DTech::g_level_of_detail * LEVEL_OF_DETAIL_REGISTRY_UNITS));
		GGame::g_game->MyInterface()->GetRenderHand()->Show(true);
		delete this;
		return NULL;
	}
	return this;
}

void LevelOfDetail::Display()
{
	if (LHSys::GetScreen().Lock(0) == 0)
	{
		int centreX = LHSys::GetScreen().Width() / 2;
		int y = LHSys::GetScreen().Height() / 2 - 16;
		centred_box(LHSys::GetScreen().Width() * 0.4f, 46);
		int length = Fonts[FONT_SIZE_MEDIUM].Length("level of detail");
		Fonts[FONT_SIZE_MEDIUM].Mess("level of detail", centreX - (length >> 1), y, &blue, &grey, FONT_NO_CURSOR);
		y += 22;
		int halfWidth = (int)(LHSys::GetScreen().Width() * 0.38f) / 2;
		int bottom = y + 10;
		draw_box(centreX - halfWidth, y, centreX + halfWidth, bottom, &grey);
		halfWidth -= 4;
		int slider = FloatToInt(halfWidth * LH3DTech::g_level_of_detail * 2.0f) - halfWidth + centreX;
		draw_box(slider - 3, y + 1, slider + 3, bottom - 1, &blue);
		LHSys::GetScreen().Unlock();
		if (LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			if (Dragging)
			{
				LHCoord mouse = LHSys::GetMouse().Pos();
				float   levelOfDetail = (mouse.x - StartX) / (halfWidth * 2.0f) + StartLevelOfDetail;
				if (levelOfDetail > 0.0f)
				{
					if (levelOfDetail < 1.0f)
					{
						LH3DTech::g_level_of_detail = levelOfDetail;
					}
					else
					{
						LH3DTech::g_level_of_detail = 1.0f;
					}
				}
				else
				{
					LH3DTech::g_level_of_detail = 0.0f;
				}
			}
			else
			{
				Dragging = true;
				StartLevelOfDetail = LH3DTech::g_level_of_detail;
				LHCoord mouse = LHSys::GetMouse().Pos();
				StartX = mouse.x;
			}
		}
		else
		{
			Dragging = false;
		}
	}
}

void LevelOfDetail::PrssKey(LH_KEY key, uint16_t modifier)
{
	Terminate();
}

void LevelOfDetail::ClickFunction(int id, int button, int data) {}
