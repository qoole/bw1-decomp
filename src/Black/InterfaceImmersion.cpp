#include "Interface.h"

#include <Lionhead/LH3DLib/development/Fish.h> /* For class FishRush */

#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Game.h"            /* For class GGame */
#include "Landscape.h"       /* For class GLandscape */
#include "LeashStatus.h"     /* For class GLeashStatus */
#include "Object.h"          /* For class Object */
#include "Player.h"          /* For class GPlayer */
#include "alexmfc.h"         /* For struct SetupBox */

IMMERSION_EFFECT_TYPE GInterface::GetHandObjectImmersion()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object != NULL)
	{
		if (object->IsOnFire())
		{
			return IMMERSION_EFFECT_TYPE_BURNING;
		}
		return object->GetInHandImmersionTexture();
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetHandOverObjectImmersion()
{
	Object* object = Collide.GetObjectA();
	if (object != NULL)
	{
		if (object->IsOnFire())
		{
			return IMMERSION_EFFECT_TYPE_BURNING;
		}
		return object->GetImmersionTexture();
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetSetupBoxImmersion()
{
	if (SetupBox::GetCurrentActiveBox() != NULL && SetupBox::GetCurrentActiveBox()->HoverWidget != NULL &&
	    SetupBox::GetCurrentActiveBox()->HoverWidget->TabStop)
	{
		if (!SetupThing::MouseCaptured && !SetupThing::RightClicked)
		{
			return IMMERSION_EFFECT_TYPE_HAND_OVER_SMOOTH;
		}
		return IMMERSION_EFFECT_TYPE_HEAVY;
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetHandOverPosImmersion()
{
	if (!Collide.GetPos().IsZero())
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Collide.GetPos(), point);
		if (FishRush::CollideWithFish(&point) != NULL)
		{
			return IMMERSION_EFFECT_TYPE_MOVING_FISH;
		}
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

void GInterface::UpdateLocalLeashesFromInterfaceStatus()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (GInterfaceStatus* interface_status = player->GetNextInterfaceStatus(NULL); interface_status != NULL;
		     interface_status = player->GetNextInterfaceStatus(interface_status))
		{
			if (interface_status->GetLeashStatus()->Activated)
			{
				interface_status->GetInterface()->SetLocalLeashFromInterfaceStatus();
			}
		}
	}
}
