#include "GameTimeConstants.h"
#include "DanceLight.h"

#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For free, malloc */

#include <Lionhead/LH3DLib/development/DynamicLightAndShadow.h> /* For class DynamicLightAndShadow */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                    /* For LHLoadData */

#include "GroupBehaviour.h" /* For class GroupBehaviour */
#include "Game.h"           /* For class GGame */
#include "Landscape.h"      /* For class GLandscape */

char DanceLight::BitmapNames[DANCE_LIGHT_BITMAP_LAST][DANCE_LIGHT_BITMAP_NAME_LENGTH] = {
	"DanceLightRed", "DanceLightGreen", "DanceLightYellow", "DanceLightBlue", "DanceLightWhite",
};
void*                     DanceLight::Bitmaps[DANCE_LIGHT_BITMAP_LAST];
LHLinkedList<DanceLight*> DanceLight::AllLights;

DanceLight::DanceLight(GroupBehaviour* behaviour)
{
	Group = 0;
	IndexInGroup = DANCE_LIGHT_NOT_ATTACHED;
	Bitmap = DANCE_LIGHT_BITMAP_RED;
	Synchronised = false;
	Brightness = 1.0f;
	On = false;
	Behaviour = behaviour;
	GLandscape::ConvertMapCoordToLandscapePoint(behaviour->Pos, LastPos);
	Pos = LastPos;
	AllLights.AddToEnd(this);
}

DanceLight::~DanceLight()
{
	if (Behaviour->DanceGroups.count > Group)
	{
		Behaviour->DanceGroups.GetAtPosition(Group)->NumLights--;
		AllLights.Remove(this);
	}
}

void DanceLight::Process()
{
	MapCoords pos;
	if (IndexInGroup < DANCE_LIGHT_NOT_ATTACHED)
	{
		GroupBehaviour::CalculateDancePosition(Behaviour->Pos, &pos, Behaviour->DanceGroups.GetAtPosition(Group),
		                                       IndexInGroup);
		LastPos = Pos;
		GLandscape::ConvertMapCoordToLandscapePoint(pos, Pos);
	}
}

void DanceLight::CloseBitmaps()
{
	for (uint32_t i = 0; i < DANCE_LIGHT_BITMAP_LAST; i++)
	{
		if (Bitmaps[i] != NULL)
		{
			free(Bitmaps[i]);
		}
		Bitmaps[i] = NULL;
	}
}

void DanceLight::InitialiseBitmaps()
{
	for (uint32_t i = 0; i < DANCE_LIGHT_BITMAP_LAST; i++)
	{
		char path[DANCE_LIGHT_BITMAP_NAME_LENGTH];
		Bitmaps[i] = malloc(DANCE_LIGHT_BITMAP_SIZE);
		sprintf(path, "Data\\Textures\\%s.raw", BitmapNames[i]);
		LHLoadData(path, Bitmaps[i], DANCE_LIGHT_BITMAP_SIZE, NULL);
	}
}

static float BrightnessTable[10] = {1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f};

void DanceLight::DrawAll()
{
	for (LHLinkedNode<DanceLight*>* node = AllLights.GetStart(); node != NULL; node = node->next.Get())
	{
		DanceLight* light = node->payload;
		if (light->On)
		{
			if (light->Synchronised)
			{
				uint32_t step = (uint32_t)light->Behaviour->Time % 10;
				float    base = BrightnessTable[step];
				float    slope = 0.0f;
				if (step < 5)
				{
					slope = -0.1f;
				}
				else if (step > 5)
				{
					slope = 0.1f;
				}
				light->Brightness = (slope * GGame::g_game->TurnFraction + base) * 0.7f;
			}
			LHPoint pos = light->LastPos + (light->Pos - light->LastPos) * GGame::g_game->TurnFraction;
			pos.x += 10.0f;
			pos.z += 10.0f;
			DynamicLightAndShadow::AddLight(&pos, (uint8_t*)Bitmaps[light->Bitmap], 6, true, light->Brightness,
			                                DynamicLightAndShadow::LIGHT_TYPE_LIGHT, false);
		}
	}
}
