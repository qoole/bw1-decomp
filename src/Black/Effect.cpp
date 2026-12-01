#include "EffectInfo.h"
#include "EffectValues.h"
#include "MagicEffectInfo.h"

#include "Game.h"
#include "GameThing.h"

GEffectInfo GEffectInfo::Infos[EFFECT_INFO_LAST];

GBaseInfo* GEffectInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = EFFECT_INFO_LAST;
	return Infos;
}

GMagicEffectInfo GMagicEffectInfo::Infos[MAGIC_TYPE_LAST];

GBaseInfo* GMagicEffectInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MAGIC_TYPE_LAST;
	return Infos;
}

void operator++(MAGIC_TYPE& type, int)
{
	type = (MAGIC_TYPE)(type + 1);
}

void EffectValues::SetupValues(const GEffectInfo* info)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		float value = info->Numbers[i];
		numbers.values[i] = value;
	}
	float radius = info->Radius;
	Radius = radius;
	Info = info;
}

int EffectValues::ApplyEffectToPoint(const LHPoint& point)
{
	return ApplyEffectToMapPos(MapCoords(point));
}

GPlayer* EffectValues::GetPlayer() const
{
	if (AppliedBy != NULL)
	{
		return AppliedBy->GetPlayer();
	}
	if (player == NULL)
	{
		return GGame::g_game->GetNeutralPlayer();
	}
	return player;
}

void EffectValues::SetToZero()
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		numbers.values[i] = 0.0f;
	}
	numbers.values[EFFECT_TYPE_ALIGNMENT_MODIFICATION] = 1.0f;
	Radius = 0.0f;
	Info = NULL;
	AppliedBy = NULL;
	player = NULL;
}

EffectNumbers& EffectNumbers::operator=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		values[i] = rhs.values[i];
	}
	return *this;
}

void EffectNumbers::operator*=(const float& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		values[i] *= rhs;
	}
}

int EffectNumbers::IsDestructive()
{
	return values[EFFECT_TYPE_BURN] > 0.0f || values[EFFECT_TYPE_CRUSH] > 0.0f || values[EFFECT_TYPE_HIT] > 0.0f ||
	       values[EFFECT_TYPE_APPLY_FORCE] > 0.0f;
}

GPlayer* EffectValues::GetCausedPlayer() const
{
	if (player != NULL)
	{
		return player;
	}
	if (AppliedBy != NULL)
	{
		return AppliedBy->GetPlayer();
	}
	return NULL;
}

void EffectValues::operator/=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		numbers.values[i] /= rhs.values[i];
	}
}
