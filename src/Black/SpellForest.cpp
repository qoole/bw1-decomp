#include "GameTimeConstants.h"
#include "SpellForest.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Forest.h"
#include "MagicEffectInfo.h"
#include "MagicForestInfo.h"
#include "MagicTree.h"
#include "MapCoords.h"
#include "Rand.h"
#include "SpellEventInfo.h"
#include "Terrain.h"
#include "TerrainMaterialInfo.h"
#include "TreeInfo.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI, FloatToInt */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <math.h>
#include <windows.h> /* For min, max */

const float ForestRadius = 11.0f;
const float ForestInnerRadius = 2.0f;
const float ForestSpiralTurnsPerTree = 17.0f / 13.0f;

inline MapCoords::MapCoords(float meters_x, float meters_z)
{
	SetX(meters_x);
	SetZ(meters_z);
	SetAltitude(0.0f);
}

void SpellForest::SetToZero()
{
	TreeAdded = false;
}

void SpellForest::ToBeDeleted(bool32_t delete_now)
{
	if (MagicForest.Get() != NULL && !(MagicForest->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest->ToBeDeleted(false);
		MagicForest = NULL;
	}
	Spell::ToBeDeleted(delete_now);
}

int SpellForest::InitWithPos(GameThing* game_thing, const MapCoords& coords, SpellCastData* cast_data,
                             const PSysProcessInfo& process_info)
{
	return Spell::InitWithPos(game_thing, coords, cast_data, process_info);
}

float SpellForest::GetForestRadius()
{
	return ForestRadius;
}

float SpellForest::GetForestInnerRadius()
{
	return ForestInnerRadius;
}

const GTreeInfo* SpellForest::GetRandomTreeInfo(const MapCoords& coords)
{
	GTerrainMaterialInfo* material = Terrain::GetMaterialInfo(coords.MapX(), coords.MapZ());
	return &GTreeInfo::Infos[material->TreeTypes[GAME_RAND(63, ARRAY_SIZE(material->TreeTypes))]];
}

float SpellForest::GetMaxSizeFromPos(const MapCoords& coords)
{
	float distance = GUtils::GetDistanceInMetres(coords, field_0xc0) * 0.5f;
	return 1.0f - distance / GetForestRadius();
}

MagicTree* SpellForest::AddTree(const MapCoords& coords, const GTreeInfo* info)
{
	GetMagicInfo();
	Forest* forest = MagicForest.Get();
	if (forest == NULL)
	{
		forest = NEW(91) Forest(coords, GetCreator());
		if (forest == NULL)
		{
			return NULL;
		}
		MagicForest = forest;
		TreeAdded = true;
	}
	float      randomAngle = GAME_FLOAT_RAND(99, TWO_PI);
	float      yAngle = randomAngle;
	float      woodValueMultiplier = GetMagicInfo()->WoodValueMultiplier;
	MagicTree* tree =
		MagicTree::Create(coords, this, info, forest, yAngle, 0.0f, woodValueMultiplier * GetTribalPower());
	if (tree != NULL)
	{
		tree->TargetScale = GetMaxSizeFromPos(coords);
	}
	return tree;
}

void SpellForest::SetMaxObjectsToCreate(int max_objects)
{
	MaxObjects = max_objects;
	if (max_objects == -1)
	{
		MaxObjects = GetMagicInfo()->MaxTrees;
	}
}

int SpellForest::GetMaxObjectsToCreate()
{
	int count = GetMagicInfo()->MaxTrees;
	if (MagicForest.Get() != NULL)
	{
		count = MagicForest->GetCount();
	}
	else if (TreeAdded)
	{
		count = 0;
	}
	return min(count, MaxObjects);
}

bool SpellForest::HasEnoughChantsAndLifeForRecast()
{
	return GetMaxObjectsToCreate() > 0;
}

void SpellForest::AdjustSpellSeedPos(MapCoords* pos)
{
	if (MagicForest.Get() != NULL)
	{
		float height = MagicForest->GetHeightHighestTree();
		pos->altitude = max(pos->altitude, height);
	}
	else
	{
		pos->altitude = -5.0f;
	}
}

uint32_t SpellForest::GetTreesWeCanAfford()
{
	float strength = GetSpellStrength() > 0.0f ? 1.0f : 0.0f;
	int   maxTrees = GetMagicInfo()->MaxTrees;
	if (MaxObjects != -1)
	{
		maxTrees = MaxObjects;
	}
	return FloatToInt(maxTrees * strength);
}

bool32_t SpellForest::CanWeAffordANewTree()
{
	uint32_t affordable = GetTreesWeCanAfford();
	return (MagicForest.Get() != NULL ? MagicForest->GetCount() : 0) < affordable;
}

bool32_t SpellForest::SpellEvent(const SpellEventInfo& info)
{
	if (info.Type != SPELL_EVENT_TYPE_NO_EFFECT && MagicForest.Get() == NULL && ApplyDefaultSpellEffect(info) == true)
	{
		int   numTrees = GetTreesWeCanAfford();
		float step = 1.0f;
		if (numTrees > 1)
		{
			step = 1.0f / (numTrees - 1.0f);
		}
		LHPoint centre = field_0xc0.GetLHPoint();
		float   totalAngle = numTrees * ForestSpiralTurnsPerTree * TWO_PI;
		for (int i = 0; i < numTrees; i++)
		{
			LHPoint pos = centre;
			float   t = i * step;
			float   radius = GetForestRadius();
			float   innerRadius = GetForestInnerRadius();
			float   distance = innerRadius + (float)sqrt(1.0f - (1.0f - t) * (1.0f - t)) * (radius - innerRadius);
			float   angle = t * totalAngle;
			LHPoint direction((float)cos(angle), 0.0f, (float)sin(angle));
			pos += direction * distance;
			MapCoords coords(pos.x, pos.z);
			if (ValidPlaceForTree(coords) && CanWeAffordANewTree())
			{
				AddTree(coords, GetRandomTreeInfo(field_0xc0));
			}
		}
	}
	return true;
}

uint32_t SpellForest::Process()
{
	float time = CoreProcess();
	return ProcessTrees(time);
}

float SpellForest::CalculateCostToMaintain()
{
	GMagicEffectInfo* effectInfo = GetMagicEffectInfo();
	float             cost = Spell::CalculateCostToMaintain();
	if (MagicForest.Get() != NULL)
	{
		cost += MagicForest->GetCount() * effectInfo->field_0x7c;
	}
	return cost;
}

GMagicForestInfo* SpellForest::GetMagicInfo() const
{
	return (GMagicForestInfo*)GMagicInfo::Infos[magic_type];
}

uint32_t SpellForest::ProcessTrees(float time)
{
	if (MagicForest.Get() != NULL && (MagicForest->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest = NULL;
		CloseDown();
	}
	if (MagicForest.Get() == NULL)
	{
		return field_0xb0 != 0 ? 1 : 5;
	}
	uint32_t affordable = GetTreesWeCanAfford();
	if (affordable < MagicForest->GetCount())
	{
		DecayTrees(MagicForest->GetCount() - affordable);
	}
	else if (affordable > MagicForest->GetCount())
	{
		GrowAllTrees();
	}
	else
	{
		GrowAllTrees();
	}
	return 1;
}

float SpellForest::GrowAllTrees()
{
	return MagicForest->GrowTrees(MagicForest->GetCount(), GetMagicInfo()->GrowAmount);
}

float SpellForest::DecayTrees(long count)
{
	return MagicForest->DecayTrees(count, GetMagicInfo()->DecayAmount);
}

void SpellForest::GetRandomTreePos(MapCoords* pos)
{
	LHPoint centre = field_0xc0.GetLHPoint();
	float distance = GetForestInnerRadius() + GAME_FLOAT_RAND(339, 1.0f) * (GetForestRadius() - GetForestInnerRadius());
	float randomAngle = GAME_FLOAT_RAND(340, TWO_PI);
	float angle = randomAngle;
	LHPoint treePos = centre + LHPoint((float)cos(angle), 0.0f, (float)sin(angle)) * distance;
	long    x = (long)(treePos.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	long    z = (long)(treePos.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL);
	pos->SetWholeX(x);
	pos->SetWholeZ(z);
	pos->SetAltitude(0.0f);
}

bool32_t SpellForest::AddRandomTree()
{
	MapCoords pos;
	pos.Clear();
	GetRandomTreePos(&pos);
	if (ValidPlaceForTree(pos))
	{
		return AddTree(pos, GetRandomTreeInfo(field_0xc0)) != NULL;
	}
	return false;
}

bool32_t SpellForest::ValidPlaceForTree(const MapCoords& coords)
{
	return coords.InBounds() && coords.IsLand() && !coords.IsFixed();
}

bool32_t SpellForest::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(TreeAdded);
		file.WritePtr(MagicForest.Get());
		file.WriteIt(MaxObjects);
		return true;
	}
	return false;
}

bool32_t SpellForest::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(TreeAdded);
		file.ReadPtr((GameThing**)&MagicForest);
		file.ReadIt(MaxObjects);
		return true;
	}
	return false;
}
