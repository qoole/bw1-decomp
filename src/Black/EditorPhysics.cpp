#include "EditorPhysics.h"

#include <stdio.h>
#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys::TheSystem */

#define PHYSICS_DATA_FIELD_COUNT    6
#define PHYSICS_EDITOR_LIST_WIDTH   0x80
#define PHYSICS_EDITOR_SLIDER_WIDTH 0x100

static int SelectedType = -1;

static char* PhysicsFieldFormats[PHYSICS_DATA_FIELD_COUNT] = {
	"Density %.2f",   //
	"SpringK %.2f",   //
	"DampK %.5f",     //
	"FrictionK %.2f", //
	"RotDamp %.2f",   //
	"WindResist %.2f" //
};

static char* PhysicsTypeNames[NUM_PHYSICS_CONSTANTS_TYPES] = {
	"Default Unmovable", //
	"Default Movable",   //
	"FootBall",          //
	"Rock",              //
	"Pot",               //
	"Hay",               //
	"Tree",              //
	"Villager",          //
	"Animal",            //
	"One Off Spell",     //
	"Spell Shield",      //
	"Fragment",          //
	"Poo",               //
	"Vortex",            //
	"Toy Ball",          //
	"Toy Die",           //
	"Toy Cuddly",        //
	"Movable Scaffold",  //
	"Fence",             //
	"Skittle",           //
	"Bowling Ball",      //
	"Champignon",        //
	"Magic Mushroom",    //
	"Toadstool"          //
};

static const float PhysicsFieldMinimums[PHYSICS_DATA_FIELD_COUNT] = {0.05f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f};
static const float PhysicsFieldMaximums[PHYSICS_DATA_FIELD_COUNT] = {3.0f, 240.0f, 10.0f, 3.0f, 1.0f, 4.0f};

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

static bool32_t SliderPressed = false;

// BW1W120 00524740 BW1M119 null
void EditPhysicsConstants();

void EditPhysicsConstants()
{
	LH3DVideo::Col black;
	LH3DVideo::Col green;
	LH3DVideo::Col yellow;
	green.r = 100;
	green.g = 250;
	green.b = 100;
	green.a = 0;
	yellow.r = 255;
	yellow.g = 255;
	yellow.b = 50;
	yellow.a = 0;
	black.r = 0;
	black.g = 0;
	black.b = 0;
	black.a = 0;
	int fontHeight = Fonts[FONT_SIZE_SMALL].Height;
	int lineHeight = fontHeight + 1;
	int listBottom = 0;
	for (int i = 0; i < NUM_PHYSICS_CONSTANTS_TYPES; i++)
	{
		LH3DVideo::RectFill(0, listBottom, PHYSICS_EDITOR_LIST_WIDTH, listBottom + fontHeight, 0);
		Fonts[FONT_SIZE_SMALL].Mess(PhysicsTypeNames[i], 0, listBottom, i == SelectedType ? &green : &yellow, &black,
		                            FONT_NO_CURSOR);
		listBottom += lineHeight;
	}
	int sliderTop = LHSys::TheSystem.screen.height - PHYSICS_DATA_FIELD_COUNT * lineHeight;
	if (SelectedType != -1)
	{
		long marker = LH3DVideo::RGB16(240, 124, 30);
		int  y = sliderTop;
		for (int j = 0; j < PHYSICS_DATA_FIELD_COUNT; j++)
		{
			char  text[64];
			float value = (&EditorPhysics::PhysicsConstants[SelectedType].Density)[j];
			sprintf(text, PhysicsFieldFormats[j], value);
			LH3DVideo::RectFill(0, y, PHYSICS_EDITOR_SLIDER_WIDTH, y + fontHeight, 0);
			Fonts[FONT_SIZE_SMALL].Mess(text, 0, y, &green, &black, FONT_NO_CURSOR);
			int position = (value - PhysicsFieldMinimums[j]) * PHYSICS_EDITOR_SLIDER_WIDTH /
			               (PhysicsFieldMaximums[j] - PhysicsFieldMinimums[j]);
			LH3DVideo::RectFill(position - 1, y, position + 1, y + fontHeight, marker);
			y += lineHeight;
		}
	}
	LHCoord mouse = LHSys::GetMouse().Pos();
	int     x = mouse.x;
	if (LHSys::TheSystem.mouse.Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
	{
		if (!SliderPressed)
		{
			SliderPressed = true;
			if (x < PHYSICS_EDITOR_LIST_WIDTH && mouse.y < listBottom)
			{
				int index = mouse.y / lineHeight;
				if (index == SelectedType)
				{
					SelectedType = -1;
				}
				else
				{
					SelectedType = index;
				}
			}
			else if (SelectedType != -1 && x < PHYSICS_EDITOR_SLIDER_WIDTH && mouse.y > sliderTop)
			{
				int field = (mouse.y - sliderTop) / lineHeight;
				(&EditorPhysics::PhysicsConstants[SelectedType].Density)[field] =
					PhysicsFieldMinimums[field] + (PhysicsFieldMaximums[field] - PhysicsFieldMinimums[field]) *
													  (x / (float)PHYSICS_EDITOR_SLIDER_WIDTH);
			}
		}
	}
	else if (SliderPressed)
	{
		SliderPressed = false;
	}
}

void EditorPhysics::Load()
{
	FILE* file = fopen("data\\physicsconstants.txt", "r");
	if (file)
	{
		int fieldCount;
		int typeCount;
		fscanf(file, "%d %d", &fieldCount, &typeCount);
		for (int i = 0; i < NUM_PHYSICS_CONSTANTS_TYPES; i++)
		{
			if (i < typeCount)
			{
				fscanf(file, "%f %f %f %f %f %f", &PhysicsConstants[i].Density, &PhysicsConstants[i].SpringK,
				       &PhysicsConstants[i].DampK, &PhysicsConstants[i].FrictionK, &PhysicsConstants[i].RotDamp,
				       &PhysicsConstants[i].WindResist);
				float* value = &PhysicsConstants[i].Density;
				for (int j = 0; j < PHYSICS_DATA_FIELD_COUNT; j++, value++)
				{
					*value = PhysicsFieldMinimums[j] < *value
					             ? (PhysicsFieldMaximums[j] > *value ? *value : PhysicsFieldMaximums[j])
					             : PhysicsFieldMinimums[j];
				}
			}
			else
			{
				PhysicsConstants[i] = PhysicsConstants[0];
			}
		}
		fclose(file);
	}
}
