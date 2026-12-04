#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For IsObjectOnScreen */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "GameTimeConstants.h"
#include "SoundGuidance.h"

#include "ColourConstants.h" /* For White */
#include "Animal.h"
#include "DeadTree.h"
#include "Game.h"
#include "Global.h"
#include "Audio.h"
#include "Game3DObject.h"
#include "HelpSystem.h"
#include "Landscape.h"
#include "GameThing.h"
#include "HelpSpritesGuidance.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Pot.h"
#include "Rand.h"
#include "Town.h"
#include "Tree.h"
#include "Villager.h"

#define HELP_SPRITES_GUIDANCE_RANGE 300.0f

struct GUIDANCE_SFX_INFO
{
	uint32_t Interval;
	int      MinHelpLevel;
	bool32_t AllowedInFirstLand;
};

static const GUIDANCE_SFX_INFO SFXInfo[GGuidance::GUIDANCE_SFX_TYPE_COUNT] = {
	{50, 1, false},    //
	{25, 1, false},    //
	{40, 1, true},     //
	{50, 1, false},    //
	{0, 0, true},      //
	{30, 1, true},     //
	{0, 1, true},      //
	{0, 1, true},      //
	{100, 1, true},    //
	{1000, 2, false},  //
	{1500, 2, false},  //
	{2000, 3, false},  //
	{1000, 2, false},  //
	{1000, 3, true},   //
	{2500, 3, false},  //
	{2500, 3, false},  //
	{1000, 4, false},  //
	{2500, 2, false},  //
	{3000, 3, false},  //
	{1000, 2, false},  //
	{1000, 2, false},  //
	{200, 1, true},    //
	{1000, 2, false},  //
	{1000, 2, false},  //
	{500, 2, false},   //
	{5000, 2, true},   //
	{5000, 2, true},   //
	{600, 1, false},   //
	{10000, 2, false}, //
	{10000, 2, false}, //
	{1000, 3, true},   //
	{0, 0, true},      //
	{0, 0, true},      //
};
bool32_t CreatureInTemple = true;

GGuidance::GGuidance() {}

GGuidance::~GGuidance() {}

void GGuidance::Close()
{
	delete PlayOptions;
	lastThings.DeleteAll();
}

void GGuidance::Init(GInterfaceStatus& status)
{
	PlayOptions = NEW(252) LH_SamplePlayOptions;
	PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
	PlayOptions->Positional = false;
	PlayOptions->Follow = false;
	PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	for (uint32_t i = 0; i < GUIDANCE_SFX_TYPE_COUNT; i++)
	{
		LastPlayedTurn[i] = max((int)GGame::g_game->data.GetGameTurn() - (int)GRand::LocalRand(SFXInfo[i].Interval), 0);
	}
	lastThings.RemoveAll();
	field_0x98 = 0;
	field_0x9c = 0;
	field_0xa0 = 0;
	HeartBeatFrequencyPerSecond = 0.0f;
	field_0xb4 = 0;
	NonInterpedHeartBeatPulseValue = 0.0f;
	PreviousHeartBeatPulseValue = 0.0f;
	field_0xc4 = 0;
	field_0xc8 = 0;
	RaiseTotemStartValue = 0.0f;
	field_0xc0 = 0;
	field_0xa8 = 30.0f;
	InterfaceStatus = &status;
	for (uint32_t j = 0; j < ARRAY_SIZE(OneOffGuidanceSaid); j++)
	{
		OneOffGuidanceSaid[j] = false;
	}
	CreatureInTemple = true;
}

uint32_t GGuidance::GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE type)
{
	return GGame::g_game->data.GameTurn - LastPlayedTurn[type];
}

GGuidance::LastThings::LastThings(GameThingWithPos* thing)
{
	this->thing = thing;
	turn = GGame::g_game->data.GameTurn;
}

uint32_t GGuidance::GetTimeBetweenPlays(GUIDANCE_SFX_TYPE type)
{
	float random = GRand::LocalFloatRand(1.0f);
	float cubed = random;
	for (int i = 0; i < 2; i++)
	{
		cubed *= random;
	}
	return GRand::LocalRand((long)(SFXInfo[type].Interval * 5 * (1.0f - cubed))) + SFXInfo[type].Interval;
}

uint32_t GGuidance::PlayNow(GUIDANCE_SFX_TYPE type)
{
	if (SFXInfo[type].AllowedInFirstLand || GGame::g_game->LandNumber != 1 || GGame::g_game->IsMultiplayerGame() ||
	    GGame::g_game->SkirmishGame)
	{
		if (GGame::g_game->help_system->GetHelpLevel() >= SFXInfo[type].MinHelpLevel)
		{
			uint32_t interval = GetTimeBetweenPlays(type);
			if (GetTimeSinceLastPlayed(type) > interval)
			{
				return true;
			}
		}
	}
	return false;
}

uint32_t GGuidance::HelpSpritesPlayNow(GUIDANCE_SFX_TYPE type)
{
	return PlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES) && PlayNow(type);
}

uint32_t GameThing::GetSampleForAttack()
{
	return 0;
}

uint32_t GameThing::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Pot::GetGuidanceResourceType()
{
	if (GetResourceType() == RESOURCE_TYPE_FOOD)
	{
		return RESOURCE_RAIN_TYPE_FOOD;
	}
	if (GetResourceType() == RESOURCE_TYPE_WOOD)
	{
		return RESOURCE_RAIN_TYPE_WOOD;
	}
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Animal::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_FOOD;
}

uint32_t Tree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

uint32_t DeadTree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

void GGuidance::StartRaiseTotemSFX(GInterfaceStatus& status, float value)
{
	status.guidance->RaiseTotemStartValue = value;
}

void GGuidance::SetHeartBeatSFXFrequencyPerSecond(float frequency)
{
	HeartBeatFrequencyPerSecond = frequency;
}

float GGuidance::GetInterpedHeartBeatPulseValue()
{
	return (NonInterpedHeartBeatPulseValue - PreviousHeartBeatPulseValue) * GGame::g_game->TurnFraction +
	       PreviousHeartBeatPulseValue;
}

float GGuidance::GetNonInterpedHeartBeatPulseValue()
{
	return NonInterpedHeartBeatPulseValue;
}

void GGuidance::HelpSpritesCreatureAttackingThem(Creature* creature, EffectValues& values)
{
	if (CreatureInTemple && HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_CREATURE_ATTACKING_THEM))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_CREATURE_ATTACKING_THEM].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_CREATURE_ATTACKING_THEM);
	}
}

void GGuidance::HelpSpritesLosingVillagers(Villager* villager)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_LOSING_VILLAGERS) && villager &&
	    villager->Pos.GetDistance(GGame::g_game->MyInterface()->Pos) < HELP_SPRITES_GUIDANCE_RANGE)
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LOSING_VILLAGERS].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_LOSING_VILLAGERS);
	}
}

void GGuidance::HelpSpritesLowOnPeople(Town& town)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_LOW_ON_PEOPLE) && town.GetPopulation() != 0 &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->Pos) < HELP_SPRITES_GUIDANCE_RANGE)
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LOW_ON_PEOPLE].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_LOW_ON_PEOPLE);
	}
}

void GGuidance::HelpSpritesLosingBelief(Town& town)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_LOSING_BELIEF) && town.GetPopulation() != 0)
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LOSING_BELIEF].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_LOSING_BELIEF);
	}
}

void GGuidance::HelpSpritesCreatureFight(Creature& creature)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_CREATURE_FIGHT))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_CREATURE_FIGHT].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_CREATURE_FIGHT);
	}
}

void GGuidance::HelpSpritesGeneralBad(MapCoords& coords)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_GENERAL_BAD) && IsPointOnScreen(&point))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_GENERAL_BAD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_GENERAL_BAD);
	}
}

void GGuidance::HelpSpritesGeneralGood(MapCoords& coords)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_GENERAL_GOOD) && IsPointOnScreen(&point))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_GENERAL_GOOD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_GENERAL_GOOD);
	}
}

void GGuidance::HelpSpritesKillingPeople(Villager& villager)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_KILLING_PEOPLE) && IsObjectOnScreen(villager.Game3dObject))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_KILLING_PEOPLE].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_KILLING_PEOPLE);
	}
}

void GGuidance::HelpSpritesOppositeAlignment(int good)
{
	GUIDANCE_SFX_TYPE type = good ? GUIDANCE_SFX_TYPE_GOOD_BEING_EVIL : GUIDANCE_SFX_TYPE_EVIL_BEING_GOOD;
	if (HelpSpritesPlayNow(type))
	{
		HELP_SPRITES_GUIDANCE info =
			good ? HELP_SPRITES_GUIDANCE_GOOD_BEING_EVIL : HELP_SPRITES_GUIDANCE_EVIL_BEING_GOOD;
		uint32_t sample = GHelpSpritesGuidance::Infos[info].GetRandomSample();
		HelpSpiritSay(sample, type);
	}
}

void GGuidance::HelpSpritesWorshippersDying()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_WORSHIPPERS_DYING))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_WORSHIPPERS_DYING].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_WORSHIPPERS_DYING);
	}
}

void GGuidance::HelpSpritesVeryGood()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_VERY_GOOD))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_VERY_GOOD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_VERY_GOOD);
	}
}

void GGuidance::HelpSpritesVeryEvil()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_VERY_EVIL))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_VERY_EVIL].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_VERY_EVIL);
	}
}

void GGuidance::HelpSpritesDestroyBuilding(Abode& abode)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_DESTROY_BUILDING) && IsObjectOnScreen(abode.Game3dObject))
	{
		uint32_t sample = GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_DESTROY_BUILDING].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_DESTROY_BUILDING);
	}
}

void GGuidance::HelpSpiritSay(unsigned long text, GUIDANCE_SFX_TYPE type)
{
	if (type == GUIDANCE_SFX_TYPE_JUST_TALK_WITH_NO_TEXT)
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithNoText");
	}
	else
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithText");
	}
	GGame::g_game->help_system->TriggerCategory(HELP_SET_CATEGORY_8);
	if (type < GUIDANCE_SFX_TYPE_COUNT)
	{
		LastPlayedTurn[type] = GGame::g_game->data.GameTurn;
	}
	LastPlayedTurn[GUIDANCE_SFX_TYPE_HELP_SPRITES] = GGame::g_game->data.GameTurn;
}

uint32_t GHelpSpritesGuidance::GetRandomSample() const
{
	return Samples[GRand::LocalRand(GetNumSamples())];
}

uint32_t GHelpSpritesGuidance::GetRandomSampleBasedOnValue(float value) const
{
	if (value < 0.0f)
	{
		value = 0.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	return Samples[GRand::LocalRand((long)(GetNumSamples() * value))];
}

uint32_t GHelpSpritesGuidance::GetNumSamples() const
{
	uint32_t count = 0;
	do
	{
		if (Samples[count] == 0)
		{
			return count;
		}
		count++;
	} while (count < ARRAY_SIZE(Samples));
	return count - 1;
}
