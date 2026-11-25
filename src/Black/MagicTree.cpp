static float unused[2];

#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "MagicTree.h"

#include "Forest.h"
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"
#include "Reaction.h"
#include "SpellForest.h"

MagicTree::MagicTree()
{
	SetToZero();
}

MagicTree::MagicTree(const MapCoords& coords, SpellForest* spell_forest, const GTreeInfo* info, Forest* forest,
                     float y_angle, float scale, float wood_value_multiplier)
	: Tree(coords, info, forest, 1.0f, y_angle, scale)
{
	SetToZero();
	WoodValueMultiplier = wood_value_multiplier;
	Magic = true;
	if (spell_forest != NULL)
	{
		PlayerNumber = spell_forest->GetPlayer()->GetPlayerNumber();
	}
	else
	{
		PlayerNumber = GGame::g_game->GetNeutralPlayer()->GetPlayerNumber();
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), 0);
}

void MagicTree::SetToZero()
{
	WoodValueMultiplier = 1.0f;
	PlayerNumber = 0;
}

MagicTree* MagicTree::Create(const MapCoords& coords, SpellForest* spell_forest, const GTreeInfo* info, Forest* forest,
                             float y_angle, float scale, float wood_value_multiplier)
{
	MagicTree* tree = NEW(39) MagicTree(coords, spell_forest, info, forest, y_angle, scale, wood_value_multiplier);
	if (tree != NULL)
	{
		tree->CallVirtualFunctionsForCreation(coords);
	}
	return tree;
}

GPlayer* MagicTree::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
}

void MagicTree::ToBeDeleted(bool32_t delete_now)
{
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		Forest* spellForest = forest;
		Reaction::RemoveAllReactionsInitiatedByObject(this);
		Tree::ToBeDeleted(delete_now);
		if (spellForest != NULL && spellForest->IsAvailable() == true &&
		    spellForest->Trees1.GetSize() + spellForest->Trees0.GetSize() == 0)
		{
			spellForest->ToBeDeleted(delete_now);
			forest = NULL;
		}
	}
}

float MagicTree::GetWoodValueMultiplier()
{
	return WoodValueMultiplier;
}

void MagicTree::StartOnFire()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_TREE);
}

void MagicTree::EndOnFire()
{
	if (!(GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP))
	{
		Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), 0);
	}
}

bool32_t MagicTree::Save(GameOSFile& file)
{
	if (Tree::Save(file))
	{
		file.WriteIt(PlayerNumber);
		file.WriteIt(WoodValueMultiplier);
		return true;
	}
	return false;
}

bool32_t MagicTree::Load(GameOSFile& file)
{
	if (Tree::Load(file))
	{
		file.ReadIt(PlayerNumber);
		file.ReadIt(WoodValueMultiplier);
		return true;
	}
	return false;
}
