static float unused[2];

#include "MagicInfo.h"

#include <string.h> /* For _stricmp */

#include "Game.h"
#include "Influence.h"
#include "MagicEffectInfo.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Spell.h"
#include "SpellSeedInfo.h"

GMagicInfo* GMagicInfo::Infos[MAGIC_TYPE_LAST];

MAGIC_TYPE GMagicInfo::GetInfoFromText(const char* text)
{
	for (int i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		if (_stricmp(text, Infos[i]->GetMagicInfoText()) == 0)
		{
			return (MAGIC_TYPE)i;
		}
	}
	return MAGIC_TYPE_LAST;
}

const char* GMagicInfo::GetMagicInfoText() const
{
	return GetMagicEffectInfo()->name;
}

GSpellSeedInfo* GMagicInfo::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SpellSeedType];
}

bool32_t GMagicInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return true;
}

bool32_t GMagicInfo::CanCast(Object* object, GameThing* caster) const
{
	return CanCast(object->Pos, caster);
}

Spell* GMagicInfo::AllocSpell(GameThing* caster) const
{
	return NEW(59) Spell(GetMagicType(), caster);
}

int GMagicInfo::Cast(const MapCoords& coords, GameThing* creator, SpellCastData* data, Spell** spell,
                     const PSysProcessInfo& info) const
{
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}
	int    result = 0;
	Spell* newSpell = AllocSpell(creator);
	if (newSpell != NULL)
	{
		result = newSpell->InitWithPos(creator, coords, data, info);
		if (result != 1)
		{
			newSpell->ToBeDeleted(false);
			newSpell = NULL;
		}
	}
	*spell = newSpell;
	return result;
}

int GMagicInfo::Cast(Object* object, GameThing* creator, SpellCastData* data, Spell** spell,
                     const PSysProcessInfo& info) const
{
	if (!GetSpellSeedInfo()->field_0x118)
	{
		return Cast(object->Pos, creator, data, spell, info);
	}
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}
	int    result = 0;
	Spell* newSpell = AllocSpell(creator);
	if (newSpell != NULL)
	{
		result = newSpell->InitWithObject(creator, object, data, info);
		if (result != 1)
		{
			newSpell->ToBeDeleted(false);
			newSpell = NULL;
		}
	}
	*spell = newSpell;
	return result;
}

bool32_t GMagicInfo::IsCastRuleOKAtPos(const MapCoords& coords, GPlayer* player) const
{
	if (!coords.InBounds())
	{
		return false;
	}
	bool32_t result = true;
	switch (CastRule)
	{
	case CAST_RULE_ANYWHERE:
		result = true;
		break;
	case CAST_RULE_ON_LAND:
		result = coords.IsLand();
		break;
	case CAST_RULE_ON_LAND_IN_INFLUENCE:
		result = coords.IsLand() &&
		         Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
		break;
	case CAST_RULE_IN_INFLUENCE:
		result = Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
		break;
	}
	return result;
}

GMagicEffectInfo* GMagicInfo::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[MagicType];
}

float GMagicEffectInfo::GetTribalPower(GPlayer* player) const
{
	float power = 1.0f;
	if (player != NULL)
	{
		for (int i = 0; i < TRIBE_TYPE_LAST; i++)
		{
			if (UsesTribalPower[i])
			{
				power *= player->TribalPower[i];
			}
		}
		if (power < 0.0f)
		{
			power = 0.5f;
		}
		else if (power > 100.0f)
		{
			power = 100.0f;
		}
		else if (power <= 0.5f)
		{
			power = 0.5f;
		}
	}
	return power;
}

TRIBE_TYPE GMagicEffectInfo::GetTribalPowerTribe(GPlayer* player) const
{
	if (player != NULL)
	{
		for (uint32_t i = 0; i < TRIBE_TYPE_LAST; i++)
		{
			if (UsesTribalPower[i] && player->TribalPower[i] > 1.0f)
			{
				return (TRIBE_TYPE)i;
			}
		}
	}
	return TRIBE_TYPE_NONE;
}

GMagicEffectInfo* GMagicInfo::GetEffectInfo() const
{
	return &GMagicEffectInfo::Infos[MagicType];
}

const GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo() const
{
	return NULL;
}

GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo()
{
	return NULL;
}

float GMagicInfo::GetTimerWhenPlayerCasting() const
{
	return GetMagicEffectInfo()->TimerWhenPlayerCasting;
}

float GMagicInfo::GetTimerWhenCreatureCasting() const
{
	return GetMagicEffectInfo()->TimerWhenCreatureCasting;
}

float GMagicInfo::GetTimerWhenCasting() const
{
	return GetMagicEffectInfo()->TimerWhenCasting;
}

float GMagicInfo::GetTimerWhenComputerPlayerCasting() const
{
	return GetMagicEffectInfo()->TimerWhenComputerPlayerCasting;
}

bool32_t GMagicInfo::IsCreatureCastsFromAbove() const
{
	return CreatureCastsFromAbove == 1;
}

MESH_LIST GMagicInfo::GetSpellSeedMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

float GMagicInfo::GetCreateCost() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

bool GMagicInfo::IsMaintainedSpell() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
		return true;
	}
	return false;
}

float GMagicInfo::GetChantsRequiredToCreate() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

float GMagicInfo::GetInRangeFactor(float value) const
{
	const GMagicEffectInfo* effectInfo = GetMagicEffectInfo();
	if (value >= effectInfo->field_0xa4 && value <= effectInfo->field_0xa8)
	{
		return 1.0f;
	}
	return 0.0f;
}
