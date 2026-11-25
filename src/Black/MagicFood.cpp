#include "GameTimeConstants.h"
#include "MagicFood.h"
#include "Game.h"         /* For class GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "MagicInfo.h"    /* For class GMagicInfo */
#include "MagicWood.h"    /* For class MagicWood */
#include "Player.h"       /* For class GPlayer */
#include "PotInfo.h"      /* For class GPotInfo */

static float unused = 0.0f;

Pot* MagicResource::Create(const MapCoords& coords, GPlayer* player, RESOURCE_TYPE type, unsigned long amount,
                           MultiMapFixed* parent)
{
	Pot* pot = NULL;
	switch (type)
	{
	case RESOURCE_TYPE_FOOD:
		pot = NEW(22) MagicFood(coords, player, amount, parent, true);
		break;
	case RESOURCE_TYPE_WOOD:
		pot = NEW(25) MagicWood(coords, player, amount, parent, true);
		break;
	}
	if (pot != NULL)
	{
		pot->CallVirtualFunctionsForCreation(coords);
	}
	return pot;
}

MagicFood::MagicFood()
{
	ClearPlayer();
}

MagicFood::MagicFood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
                     bool32_t create_reaction)
	: PileFood(coords, GetMagicFoodInfo(), resource, parent, NULL, create_reaction, 0.0f, 1.0f)
{
	ClearPlayer();
	if (player == NULL)
	{
		player = GGame::g_game->GetNeutralPlayer();
	}
	Player = player;
	SetScale(GetMagicFoodScale());
}

MagicFood::~MagicFood() {}

void MagicFood::ClearPlayer()
{
	Player = NULL;
}

const GPotInfo* MagicFood::GetMagicFoodInfo()
{
	return &GPotInfo::InfoList[POT_INFO_MAGIC_FOOD];
}

GMagicInfo* MagicFood::GetMagicInfo()
{
	return GMagicInfo::Infos[MAGIC_TYPE_FOOD];
}

void MagicFood::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	PileFood::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetCastDynamicShadow(false);
		Game3dObject->SetShadowOnTexture(false);
	}
}

float MagicFood::GetMagicFoodScale()
{
	return MAGIC_FOOD_SCALE;
}

uint32_t MagicFood::GetResourceAmount()
{
	return ResourceAmount;
}

bool32_t MagicFood::Save(GameOSFile& file)
{
	if (PileFood::Save(file))
	{
		file.WritePtr(Player);
		return true;
	}
	return false;
}

bool32_t MagicFood::Load(GameOSFile& file)
{
	if (PileFood::Load(file))
	{
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}
