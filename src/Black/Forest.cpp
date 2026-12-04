#include "GameTimeConstants.h"
#include "Forest.h"

#include "FootpathLink.h"                          /* For FootpathLink */
#include "ForestInfo.h"                            /* For GForestInfo */
#include "Game.h"                                  /* For GGame */
#include "GameOSFile.h"                            /* For GameOSFile */
#include "LandscapeConstants.h"                    /* For LandscapeExtent */
#include "Player.h"                                /* For GPlayer */
#include "Rand.h"                                  /* For GAME_RAND */
#include "Script.h"                                /* For SCRIPT_FEATURE_COMMANDS_CREATE_FOREST */
#include "Setup.h"                                 /* For GSetup */
#include "Town.h"                                  /* For Town */
#include "Utils.h"                                 /* For GUtils */
#include "WinCondition.h"                          /* For WC_GROW_TREES */
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <stdio.h>
#include <string.h>

class SortTreesOnDistanceFromForest : public Tree
{
public:
	// BW1W120 0053a890 BW1M119 010fa3b0
	float DistanceToForest();

	// BW1W120 inlined BW1M119 010f9ef0
	bool32_t operator<(SortTreesOnDistanceFromForest& other) { return DistanceToForest() < other.DistanceToForest(); }
};

static GForestInfo ForestInfo;
static uint32_t    NextForestId = 1;
static uint32_t    LastTreeCreatedTurn;

Forest::Forest(const MapCoords& coords, GameThing* creator)
	: Container(coords, &ForestInfo, creator == NULL ? NULL : creator->GetPlayer())
{
	IsScenic = false;
	FootpathLink = NULL;
	BigForestObject = NULL;
	GGame::g_game->GameLists.forests.AddToFirst(this);
	id = NextForestId++;
}

bool32_t Forest::IsFunctional()
{
	return IsAvailable() == true && GetCount() != 0;
}

uint32_t Forest::GetSaveType()
{
	return GAME_THING_TYPE_FOREST;
}

uint32_t Forest::GetCreatureBeliefType()
{
	return 1;
}

uint32_t Forest::GetCreatureBeliefListType()
{
	return 0;
}

bool32_t Forest::IsSuitableForCreatureActivity()
{
	return true;
}

bool32_t Forest::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Forest::IsForest()
{
	return true;
}

bool32_t Forest::IsFootpathLink()
{
	return true;
}

GFootpathLink* Forest::GetFootpathLink()
{
	return FootpathLink;
}

Forest::Forest(const MapCoords& coords, uint32_t forest_id) : Container(coords, &ForestInfo, NULL)
{
	IsScenic = false;
	FootpathLink = NULL;
	BigForestObject = NULL;
	if (forest_id == 0)
	{
		id = NextForestId++;
	}
	else
	{
		id = forest_id;
		if (NextForestId < forest_id)
		{
			NextForestId = forest_id + 1;
		}
	}
	GGame::g_game->GameLists.forests.AddToFirst(this);
}

void Forest::ToBeDeleted(bool32_t delete_now)
{
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	while ((node = Trees0.GetHead()) != NULL)
	{
		SortTreesOnDistanceFromForest* tree = node->GetData();
		Trees0.Remove(tree);
		tree->ToBeDeleted(false);
	}
	while ((node = Trees1.GetHead()) != NULL)
	{
		SortTreesOnDistanceFromForest* tree = node->GetData();
		Trees1.Remove(tree);
		tree->ToBeDeleted(false);
	}
	GGame::g_game->GameLists.forests.Remove(this);
	RemoveForestFromTowns(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

void Forest::ProcessForests()
{
	Forest* next;
	for (Forest* forest = GGame::g_game->GameLists.forests.Get(); forest != NULL; forest = next)
	{
		next = forest->next.Get();
		forest->Process();
	}
}

void Forest::Process()
{
	if (BigForestObject == NULL && Trees0.GetSize() == 0 && Trees1.GetSize() == 0)
	{
		if (EmptyCountdown != 0)
		{
			EmptyCountdown--;
			if (EmptyCountdown < 2)
			{
				ToBeDeleted(false);
			}
		}
		else
		{
			EmptyCountdown = FOREST_EMPTY_COUNTDOWN;
		}
		return;
	}
	if (IsScenic == true)
	{
		return;
	}
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		SortTreesOnDistanceFromForest* tree = node->GetData();
		if (!tree->Process())
		{
			Trees1.Remove(tree);
			Trees0.Insert(tree);
		}
	}
	float chance = GAME_FLOAT_RAND(166, FOREST_NEW_TREE_TIME_RANGE) + FOREST_NEW_TREE_BASE_TIME;
	float treeFactor = (float)Trees0.GetSize() / FOREST_FULL_TREE_COUNT;
	if (treeFactor >= 1.0f)
	{
		treeFactor = 1.0f;
	}
	float turnFactor = (float)(GGame::g_game->data.GameTurn - LastTreeCreatedTurn) / FOREST_TREE_CREATE_TURNS;
	NewTreeTimer++;
	if (chance < (float)NewTreeTimer * (treeFactor * turnFactor))
	{
		NewTreeTimer = 0;
		Tree* tree = CreateNewTreeIfPossible();
		if (tree != NULL)
		{
			GPlayer* player = tree->Pos.CalculateMostInfluentialPlayer();
			if (player != NULL && !player->IsNeutral())
			{
				player->AddToCondition(WC_GROW_TREES, 1);
			}
		}
	}
}

Tree* Forest::CreateNewTreeIfPossible()
{
	LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> iterator(Trees0);
	for (int skip = GAME_RAND(191, Trees0.GetSize() / 2 + 1); skip > 0 && iterator.MoreToDo(); skip--)
	{
		iterator++;
	}
	return TryToCreateTreeAt(iterator.Get());
}

Tree* Forest::TryToCreateTreeAt(Tree* tree)
{
	float     angle;
	float     rings;
	MapCoords pos = tree->Pos;
	angle = GAME_FLOAT_RAND(212, TWO_PI);
	rings = 0.0f;
	do
	{
		uint32_t distance = GAME_RAND(215, 5) + 5;
		float    tries = 0.0f;
		do
		{
			MapCoords candidate = pos + GUtils::GetPosFromAngle(angle, (float)distance);
			if (!Tree::IsOkToCreateAtPos(candidate))
			{
				distance = (distance + 2) % 10;
			}
			else
			{
				LastTreeCreatedTurn = GGame::g_game->data.GameTurn;
				return Tree::Create(candidate, tree->GetInfo(), this, GAME_FLOAT_RAND(222, 0.4f) + 0.8f,
				                    GAME_FLOAT_RAND(222, TWO_PI), 0.1f);
			}
		} while ((tries += 1.0f) < 5.0f);
		rings += 1.0f;
		angle += PI_F / 16.0f;
	} while (rings < FOREST_TREE_CREATE_MAX_RINGS);
	return NULL;
}

Forest* Forest::FindClosestForest(const MapCoords& pos, float max_distance, bool32_t empty_only)
{
	Forest* closest = NULL;
	for (Forest* forest = GGame::g_game->GameLists.forests.Get(); forest != NULL; forest = forest->next.Get())
	{
		float distance = GUtils::GetDistanceInMetres(pos, forest->Pos);
		if (distance < max_distance &&
		    (empty_only ? forest->GetCount() == 0 && forest->BigForestObject == NULL : forest->GetCount() != 0))
		{
			max_distance = distance;
			closest = forest;
		}
	}
	return closest;
}

void Forest::RemoveTree(Tree* tree)
{
	if (tree->IsGrowing())
	{
		if (Trees1.GetSize() != 0 && Trees1.Remove((SortTreesOnDistanceFromForest*)tree))
		{
			return;
		}
		Trees0.Remove((SortTreesOnDistanceFromForest*)tree);
		return;
	}
	if (Trees0.GetSize() != 0 && Trees0.Remove((SortTreesOnDistanceFromForest*)tree))
	{
		return;
	}
	Trees1.Remove((SortTreesOnDistanceFromForest*)tree);
}

void Forest::AddTree(Tree* tree)
{
	tree->forest = this;
	if (!tree->IsGrowing())
	{
		Trees0.Insert((SortTreesOnDistanceFromForest*)tree);
		return;
	}
	Trees1.Insert((SortTreesOnDistanceFromForest*)tree);
}

float Forest::DecayTrees(long count, float amount)
{
	float                                       total = 0.0f;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float decayed = node->GetData()->Decay(amount);
		if (decayed > 0.0f)
		{
			total += decayed;
		}
	}
	for (OrderedNode<SortTreesOnDistanceFromForest>* grownNode = Trees0.GetHead(); grownNode != NULL; grownNode = next)
	{
		next = grownNode->next;
		float decayed = grownNode->GetData()->Decay(amount);
		if (decayed > 0.0f)
		{
			total += decayed;
		}
	}
	return total;
}

float Forest::GrowTrees(long count, float amount)
{
	float                                       total = 0.0f;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float grown = node->GetData()->Grow(amount, false, false);
		if (grown > 0.0f)
		{
			total += grown;
		}
	}
	for (OrderedNode<SortTreesOnDistanceFromForest>* grownNode = Trees0.GetHead(); grownNode != NULL; grownNode = next)
	{
		next = grownNode->next;
		float grown = grownNode->GetData()->Grow(amount, false, false);
		if (grown > 0.0f)
		{
			total += grown;
		}
	}
	return total;
}

Tree* Forest::GetTree(unsigned long index)
{
	if (index >= GetCount())
	{
		return NULL;
	}
	if (index < Trees1.GetSize())
	{
		for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> growing(Trees1); growing.MoreToDo(); growing++)
		{
			if (index-- == 0)
			{
				return growing.Get();
			}
		}
	}
	index -= Trees1.GetSize();
	for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> grown(Trees0); grown.MoreToDo(); grown++)
	{
		if (index-- == 0)
		{
			return grown.Get();
		}
	}
	return NULL;
}

Tree* Forest::GetNextTree(Tree* tree)
{
	LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> growing(Trees1);
	LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> grown(Trees0);
	if (tree == NULL)
	{
		if (growing.MoreToDo())
		{
			return growing.Get();
		}
		if (grown.MoreToDo())
		{
			return grown.Get();
		}
		return NULL;
	}
	while (growing.MoreToDo())
	{
		SortTreesOnDistanceFromForest* current = growing.Get();
		growing++;
		if (current == tree)
		{
			if (growing.MoreToDo())
			{
				return growing.Get();
			}
			if (grown.MoreToDo())
			{
				return grown.Get();
			}
			return NULL;
		}
	}
	while (grown.MoreToDo())
	{
		SortTreesOnDistanceFromForest* current = grown.Get();
		grown++;
		if (current == tree)
		{
			if (grown.MoreToDo())
			{
				return grown.Get();
			}
			return NULL;
		}
	}
	return NULL;
}

float Forest::GetHeightHighestTree()
{
	float                                       height = 0.0f;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float treeHeight = node->GetData()->GetHeight();
		if (height <= treeHeight)
		{
			height = treeHeight;
		}
	}
	for (OrderedNode<SortTreesOnDistanceFromForest>* grownNode = Trees0.GetHead(); grownNode != NULL; grownNode = next)
	{
		next = grownNode->next;
		float treeHeight = grownNode->GetData()->GetHeight();
		if (height <= treeHeight)
		{
			height = treeHeight;
		}
	}
	return height;
}

uint32_t Forest::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved && IsScenic != true && GetWoodValue() != 0.0f)
	{
		if (&coords != NULL)
		{
			Pos - coords;
		}
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FOREST), id,
		        Pos.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
		if (GetFootpathLink() != NULL)
		{
			GetFootpathLink()->SaveObject(file, &coords);
		}
	}
	return saved;
}

float SortTreesOnDistanceFromForest::DistanceToForest()
{
	if (GetForest() == NULL)
	{
		return 0.0f;
	}
	return GUtils::GetDistanceInMetres(Pos, GetForest()->Pos);
}

Tree* Forest::GetForestCentreTree()
{
	Tree* grownTree = NULL;
	Tree* growingTree = NULL;
	if (Trees1.GetHead() != NULL)
	{
		growingTree = Trees1.GetHead()->GetData();
	}
	if (Trees0.GetHead() != NULL)
	{
		grownTree = Trees0.GetHead()->GetData();
	}
	if (growingTree == NULL)
	{
		return grownTree;
	}
	if (grownTree == NULL)
	{
		return growingTree;
	}
	if (GUtils::GetDistanceInMetres(growingTree->Pos, Pos) < GUtils::GetDistanceInMetres(grownTree->Pos, Pos))
	{
		return growingTree;
	}
	return grownTree;
}

bool32_t Forest::AddFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink = NEW(579) GFootpathLink;
	}
	GetFootpathLink()->AddFootpath(footpath);
	return true;
}

bool32_t Forest::RemoveFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink->RemoveFootpath(footpath);
		return true;
	}
	return false;
}

float Forest::GetDesireDistanceModifierForLair(float distance, float max_distance)
{
	GUtils::SigmoidThreshold(-0.9f, (float)(GetCount() / 20));
	return GUtils::SigmoidThreshold(-0.9f, -(distance / max_distance));
}

MapCoords Forest::GetNearestEdgeToPos(const MapCoords& pos)
{
	if (BigForestObject != NULL)
	{
		MapCoords edge = BigForestObject->GetNearestEdgeToPos(pos);
		return edge;
	}
	return Pos;
}

bool32_t Forest::Save(GameOSFile& file)
{
	if (Container::Save(file))
	{
		file.WriteSafe(IsScenic);
		file.WritePtr(FootpathLink);
		file.WriteSafe(id);
		file.WriteSafe(Trees0);
		file.WriteSafe(Trees1);
		file.WritePtr(BigForestObject);
		file.WriteSafe(LastTreeCreatedTurn);
		file.WriteSafe(NextForestId);
		return true;
	}
	return false;
}

bool32_t Forest::Load(GameOSFile& file)
{
	if (Container::Load(file))
	{
		file.ReadSafe(IsScenic);
		file.ReadPtr((GameThing**)&FootpathLink);
		file.ReadSafe(id);
		file.ReadSafe(Trees0);
		file.ReadSafe(Trees1);
		file.ReadPtr((GameThing**)&BigForestObject);
		file.ReadSafe(LastTreeCreatedTurn);
		file.ReadSafe(NextForestId);
		return true;
	}
	return false;
}

float Forest::GetWoodValue()
{
	float wood = 0.0f;
	if (BigForestObject != NULL)
	{
		wood = BigForestObject->GetWoodValue();
	}
	for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> growing(Trees1); growing.MoreToDo(); growing++)
	{
		wood += growing.Get()->GetWoodValue();
	}
	for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> grown(Trees0); grown.MoreToDo(); grown++)
	{
		wood += grown.Get()->GetWoodValue();
	}
	return wood;
}

void Forest::OnClearMap()
{
	LastTreeCreatedTurn = 0;
	NextForestId = 1;
}

uint32_t Forest::GetNearestPathTo(const MapCoords& param_1, float param_2, int param_3)
{
	return 0;
}

void Forest::UseFootpathIfNecessary(Living* living, const MapCoords& coords, unsigned char state)
{
	if (GetFootpathLink() != NULL)
	{
		GetFootpathLink()->UseFootpathIfNecessary(living, coords, state, this);
		return;
	}
	GameThingWithPos::UseFootpathIfNecessary(living, coords, state);
}

void Forest::RemoveForestFromTowns(Forest* forest)
{
	for (LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		node->payload->RemoveForest(forest);
	}
}

char* Forest::GetDebugText()
{
	return "Forest:";
}

const char* Forest::GetText()
{
	return "Forest";
}
