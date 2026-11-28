#include <ctype.h>
#include "TempleRoom.h"

#include <ctype.h>  /* For iswspace */
#include <string.h> /* For memset */
#include <wchar.h>  /* For wcscat, wcscpy, wcslen, wcsncat, wcsncpy, wcsstr */

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES */

#include "Alignment.h"                  /* For GAlignment */
#include "ControlMap.h"                 /* For struct ControlMap */
#include "Creature.h"                   /* For class Creature */
#include "CreatureMental.h"             /* For class CreatureMental */
#include "CreatureAttitudeToCreature.h" /* For class CreatureAttitudeToCreature */
#include "CreaturePhysical.h"           /* For class CreaturePhysical */
#include "CreatureReceiveSpell.h"       /* For struct CreatureReceiveSpell */
#include "GameStats.h"                  /* For class GameStats */
#include "HelpText.h"                   /* For struct HelpTextData */
#include "Player.h"                     /* For class GPlayer */
#include "PlayerProfile.h"              /* For struct PlayerProfile */
#include "Temple.h"                     /* For struct Temple */
#include "Game.h"                       /* For class GGame */
#include "GameTimeConstants.h"

// BW1W120 00e36104
extern unsigned long ScrollTextSize;

void TempleRoom::AddRawText(wchar_t* text, wchar_t* raw_text)
{
	if (wcslen(text) + wcslen(raw_text) < 7000)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(raw_text, text);
		AddNewLine(text);
	}
}

void TempleRoom::AddText(wchar_t* text, unsigned long help_text, unsigned long param_3)
{
	if (help_text == 0)
	{
		return;
	}
	switch (help_text)
	{
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES),
		                  GGame::g_game->temple->GetNumberOfChallenges());
		break;
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES),
		                  GGame::g_game->temple->GetNumberOfCompletedChallenges());
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NAME: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NAME), (wchar_t*)creature->name);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AGE: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_AGE),
			                  creature->physical->GetAge());
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH),
			                  (long)(creature->GetLife() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT),
				HelpTextData::GetTextL(GAlignment::GetDiscreteAlignmentValue(creature->alignment->GetValue()) +
			                           HELP_TEXT_ALIGNMENT_01));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY),
			                  (long)(creature->physical->GetEnergy() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH),
			                  (long)(creature->physical->GetStrength() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS),
			                  (long)(creature->physical->GetFatness() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION),
			                  (long)(creature->physical->GetExhaustion() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION),
			                  (long)(creature->physical->GetDehydration() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ITCHINESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ITCHINESS),
			                  (long)(creature->physical->GetItchiness() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO),
			                  (long)(creature->physical->GetAmountOfPoo() * 100.0));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED),
			                  creature->NumPeopleKilled);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED),
			                  creature->NumAnimalsKilled);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED),
			                  creature->NumCreaturesKilled);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT),
			                  creature->NumBattlesFought);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON),
			                  creature->NumBattlesWon);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS),
			                  creature->NumPoos);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN),
			                  creature->NumMushroomsEaten);
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			unsigned long level = (unsigned long)((creature->physical->GetWarmth() + 1.0f) * 0.5f * 5.0f);
			if (level > 4)
			{
				level = 4;
			}
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_WARM_01 + level));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			unsigned long level = (unsigned long)(creature->physical->Illness * 5.0f);
			if (level > 4)
			{
				level = 4;
			}
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_ILL_01 + level));
		}
		break;
	}
	case HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			unsigned long slot = 0;
			while (slot < CREATURE_RECEIVE_SPELL_SLOTS && creature->ReceiveSpell->data[slot].State == 0)
			{
				slot++;
			}
			if (slot == CREATURE_RECEIVE_SPELL_SLOTS)
			{
				SubstituteText(
					text,
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED),
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_101));
			}
			else
			{
				SubstituteText(
					text,
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED),
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_CREATURE_RECEIVED_SPELL_01 + slot));
			}
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_GREEDY: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_GREEDY),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_HUNGER));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_LETHARGIC: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_LETHARGIC),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_TIREDNESS));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_ANGRY: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_ANGRY),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_ANGER));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text,
			               HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_COMPASSION));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_TERRIFIED: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_TERRIFIED),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_FEAR));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_PLAYFUL: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_PLAYFUL),
			               creature->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_TO_PLAY));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER),
				HelpTextDataBase::HelpTextDatabase.GetHelpText(
					GAlignment::GetDiscreteAlignmentValue(creature->mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe) +
					HELP_TEXT_ALIGNMENT_01));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			float attention = creature->physical->NumGameTicksAlive != 0
			                      ? (float)creature->mind->AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe /
			                            (float)creature->physical->NumGameTicksAlive
			                      : 0.0f;
			unsigned long level = (unsigned long)(attention * 5.0f);
			if (level > 4)
			{
				level = 4;
			}
			SubstituteText(text,
			               HelpTextDataBase::HelpTextDatabase.GetHelpText(
							   HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME),
			               HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_HOW_MUCH_01 + level));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			CREATURE_DESIRES desire =
				creature->mind->AttitudeToPlayer.PerceivedPlayerDesires.GetDominantDesire(creature);
			if (desire < NUM_CREATURE_DESIRES)
			{
				SubstituteText(
					text,
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE),
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_CREATURE_CURRENT_DESIRE_FIRST_PERSON_01));
			}
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(
				text,
				HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START),
				(wchar_t*)creature->mind->AttitudesToCreatures.GetAtPosition(param_3)->creature->name);
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteText(
				text,
				HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END),
				HelpTextDataBase::HelpTextDatabase.GetHelpText(
					GAlignment::GetDiscreteAlignmentValue(
						creature->mind->AttitudesToCreatures.GetAtPosition(param_3)->HowNice) +
					HELP_TEXT_ALIGNMENT_01));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			unsigned long level =
				(unsigned long)(creature->mind->AttitudesToCreatures.GetAtPosition(param_3)->HowMuchAttentionPaidToMe *
			                    5.0f);
			if (level > 4)
			{
				level = 4;
			}
			SubstituteText(text,
			               HelpTextDataBase::HelpTextDatabase.GetHelpText(
							   HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM),
			               HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_HOW_MUCH_01 + level));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_TOWNS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_TOWNS),
				creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_TOWN));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text,
				HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES),
				creature->mind->AttitudesToCreatures.count);
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS),
				creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_CITADEL));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS),
				creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FLOCK));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS),
				creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FOREST));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_KINDNESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_KINDNESS),
				(long)(creature->mind->InnatePersonality.Niceness * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_AGGRESSION: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_AGGRESSION),
				(long)(creature->mind->InnatePersonality.Aggression * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_LETHARGY: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_LETHARGY),
				(long)(creature->mind->InnatePersonality.Lethargy * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_FRIENDLINESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_FRIENDLINESS),
				(long)(creature->mind->InnatePersonality.Friendliness * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_COMMUNICATIVENESS: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text,
				HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_COMMUNICATIVENESS),
				(long)(creature->mind->InnatePersonality.Communicativeness * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_EXTROVERSION: {
		Creature* creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
		if (creature != NULL)
		{
			SubstituteInteger(
				text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_PERSONALITY_INNATE_EXTROVERSION),
				(long)(creature->mind->InnatePersonality.Extroversion * 100.0f));
		}
		break;
	}
	case HELP_TEXT_ROOM_TOTAL_POPULATION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_TOTAL_POPULATION),
		                  GGame::g_game->data.WorldPopulation);
		break;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_BELIEVE_IN_YOU:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERCENT_OF_POPULATION_BELIEVE_IN_YOU),
			(long)(GGame::g_game->players[GGame::g_game->PlayerIndex].GetProportionOfWorldPopulationWhoBelieveInMe() *
		           100.0f));
		break;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_THAT_ARE_MALE:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERCENT_OF_POPULATION_THAT_ARE_MALE),
			(long)(GGame::g_game->players[GGame::g_game->PlayerIndex].GetPercentageOfMalesInTheWorld() * 100.0f));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_DEATHS_IN_YOUR_REGION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_DEATHS_IN_YOUR_REGION),
		                  GGame::g_game->players[GGame::g_game->PlayerIndex].GetTotalDeathsInWholeWorld());
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BIRTHS_IN_YOUR_REGION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BIRTHS_IN_YOUR_REGION),
		                  GGame::g_game->players[GGame::g_game->PlayerIndex].GetTotalBirthsInWholeWorld());
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDINGS_BUILT: {
		GameStats* stats = GGame::g_game->players[GGame::g_game->PlayerIndex].GetStats();
		if (stats != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BUILDINGS_BUILT),
			                  stats->GetTotalBuildings());
		}
		break;
	}
	case HELP_TEXT_ROOM_NUMBER_OF_WONDERS_BUILT: {
		GameStats* stats = GGame::g_game->players[GGame::g_game->PlayerIndex].GetStats();
		if (stats != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_WONDERS_BUILT),
			                  stats->GetTotalWonders());
		}
		break;
	}
	case HELP_TEXT_ROOM_NUMBER_OF_DISCIPLES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_DISCIPLES),
		                  GGame::g_game->players[GGame::g_game->PlayerIndex].GetTotalNumberOfDisciples());
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDERS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BUILDERS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_BUILDER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BREEDERS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BREEDERS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_BREEDER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FISHERMEN:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FISHERMEN),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_FISHERMAN));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FARMERS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FARMERS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_FARMER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FORESTERS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FORESTERS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_FORESTER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_PROTECTORS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_PROTECTORS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_PROTECTION));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_MISSIONARIES:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_MISSIONARIES),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_MISSIONARY));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_CRAFTSMEN:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_CRAFTSMEN),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_CRAFTSMAN));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_TRADERS:
		SubstituteInteger(
			text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_TRADERS),
			GGame::g_game->players[GGame::g_game->PlayerIndex].GetNumberOfDisciples(VILLAGER_DISCIPLE_TRADER));
		break;
	case HELP_TEXT_PLAYERTHANKS:
		SubstituteText(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_PLAYERTHANKS),
		               PlayerProfile::Profile.CurrentProfile);
		break;
	case HELP_TEXT_PAUSE_STATS_108: {
		GPlayer* player = GGame::g_game->MyPlayer();
		if (player != NULL && player->GetStats() != NULL)
		{
			wchar_t buffer[0x200];
			memset(buffer, 0, sizeof(buffer));
			UNICODE_sprintf(buffer, L"%s: %i", HelpTextData::GetTextL(HELP_TEXT_PAUSE_STATS_108),
			                GGame::g_game->MyPlayer()->GetStats()->TotalNumSacrifices);
			SeeIfAnyCuttingUpOfTheTextNeedsDoing(buffer, text);
		}
		break;
	}
	default: {
		if (wcslen(HelpTextDataBase::HelpTextDatabase.GetHelpText(help_text)) + wcslen(text) >= 7000)
		{
			return;
		}
		wchar_t buffer[0x800];
		wcscpy(buffer, HelpTextDataBase::HelpTextDatabase.GetHelpText(help_text));
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(buffer, text);
		break;
	}
	}
	AddNewLine(text);
}

void TempleRoom::SubstituteInteger(wchar_t* text, wchar_t* raw_text, unsigned long value)
{
	wchar_t numberText[0x80];
	memset(numberText, 0, sizeof(numberText));
	wchar_t* tag = wcsstr(raw_text, L"$I");
	if (tag == NULL)
	{
		tag = raw_text + wcslen(raw_text);
	}
	int headLength = wcslen(raw_text);
	tag += 2;
	int     tailLength = wcslen(tag);
	wchar_t newText[0x40];
	memset(newText, 0, sizeof(newText));
	headLength -= tailLength;
	headLength -= 2;
	wcsncat(newText, raw_text, headLength);
	UNICODE_sprintf(numberText, L"%i", value);
	wcscat(newText, numberText);
	wcsncat(newText, tag, tailLength);
	if (wcslen(text) + wcslen(newText) < 7000)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(newText, text);
	}
}

void TempleRoom::SubstituteText(wchar_t* text, wchar_t* raw_text, wchar_t* substitute)
{
	wchar_t* buffer = NEW(733) wchar_t[wcslen(substitute) + 1];
	memset(buffer, 0, wcslen(substitute) + 1);
	wchar_t* tag = wcsstr(raw_text, L"$s");
	int      headLength = wcslen(raw_text);
	tag += 2;
	int     tailLength = wcslen(tag);
	wchar_t newText[0x400];
	memset(newText, 0, sizeof(newText));
	headLength -= tailLength;
	headLength -= 2;
	wcsncat(newText, raw_text, headLength);
	UNICODE_sprintf(buffer, L"%s", substitute);
	wcscat(newText, buffer);
	wcsncat(newText, tag, tailLength);
	delete buffer;
	if (wcslen(text) + wcslen(newText) < 7000)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(newText, text);
	}
}

void TempleRoom::SeeIfAnyCuttingUpOfTheTextNeedsDoing(wchar_t* text, wchar_t* new_text)
{
	wchar_t mouseText[0x100];
	wchar_t keyText[0x100];
	wchar_t workText[0x400];
	wchar_t numberText[0x20];
	int     pictureIndex;
	int     actionIndex;

	wcscpy(workText, text);
	pictureIndex = -1;
	actionIndex = -1;
	int length = wcslen(workText);
	for (int i = 0; i < length; i++)
	{
		wchar_t* current = &workText[i];
		if (workText[i] == '$' || workText[i] == '/' || workText[i] == '\\')
		{
			wchar_t next = workText[i + 1];
			if (next == 'g' || next == 'G')
			{
				i += 2;
				*current = 0;
				int start = i;
				while (i < length && !iswspace(workText[i]))
				{
					i++;
				}
				wcsncpy(numberText, &workText[start], i - start);
				numberText[i - start] = 0;
				pictureIndex = _wtoi(numberText);
			}
			else if (next == 'm' || next == 'M')
			{
				i += 2;
				*current = 0;
				int start = i;
				while (i < length && !iswspace(workText[i]))
				{
					i++;
				}
				wcsncpy(numberText, &workText[start], i - start);
				numberText[i - start] = 0;
				actionIndex = _wtoi(numberText);
				if (actionIndex >= 0 && actionIndex < 0x21)
				{

					wcscat(workText, L"(");
					keyText[0] = 0;
					mouseText[0] = 0;
					BindableAction* action = &GGame::g_game->control_map->BindableActions[actionIndex];
					action->GetKeyText(keyText);
					action->GetMouseText(mouseText);
					if (keyText[0] != 0)
					{
						wcscat(workText, keyText);
					}
					if (mouseText[0] != 0)
					{
						wchar_t* mouse = mouseText;
						while (iswspace(*mouse) && *mouse != 0)
						{
							mouse++;
						}
						if (*mouse == '(')
						{
							mouse++;
						}
						if (mouse[wcslen(mouse) - 1] == ')')
						{
							mouse[wcslen(mouse) - 1] = 0;
						}
						if (*mouse != 0)
						{
							if (keyText[0] != 0)
							{
								wcscat(workText, L" ");
							}
							wcscat(workText, mouse);
						}
					}
					wcscat(workText, L")");
				}
			}
			else
			{
				while (i < length && !iswspace(workText[i]))
				{
					workText[i] = 0xf8fe;
					i++;
				}
			}
		}
	}

	unsigned long width;
	do
	{
		width = (unsigned long)(ScrollFont->GetStringWidth(workText, wcslen(workText), (float)ScrollTextSize) * 1.75f);
		if (width >= 230)
		{
			unsigned long cut = (unsigned long)((float)wcslen(workText) * (230.0f / (float)width));
			for (unsigned long i = 0; i < wcslen(workText); i++)
			{
				if (workText[i] == ' ' || workText[i] == 0xf8fe)
				{
					if ((float)i / (float)wcslen(workText) < 230.0f / (float)width)
					{
						cut = i;
					}
				}
			}
			wcsncat(new_text, workText, cut);
			AddNewLine(new_text);
			if (workText[cut] == ' ' || workText[cut] == 0xf8fe)
			{
				cut++;
			}
			wcscpy(workText, &workText[cut]);
		}
		else
		{
			wcscat(new_text, workText);
			AddNewLine(new_text);
		}
	} while (width >= 230);

	if (pictureIndex >= 0)
	{
		wchar_t marker[3];
		marker[0] = 0xf8ff;
		marker[1] = (wchar_t)(pictureIndex + 0xf8fe);
		marker[2] = 0;
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
	if (actionIndex >= 0)
	{
		wchar_t marker[3];
		marker[0] = 0xf900;
		marker[1] = (wchar_t)(actionIndex + 0xf8fe);
		marker[2] = 0;
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
}
