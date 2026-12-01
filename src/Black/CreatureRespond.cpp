#include "GameTimeConstants.h"

#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For Creature */
#include "CreatureForcedAction.h" /* For CreatureForcedAction */
#include "CreatureMental.h"       /* For CreatureMental */
#include "CreatureMentalBelief.h" /* For CreatureBeliefAboutCreature */
#include "Object.h"               /* For Object */

int Creature::DecideToRespondToCreature(CreatureBeliefAboutCreature* belief)
{
	CreatureDesiresTried desiresTried;
	return DecideToRespondToCreature(belief, desiresTried);
}

int Creature::DecideToRespondToCreature(CreatureBeliefAboutCreature* belief, CreatureDesiresTried& desires_tried)
{
	Object*              object = dynamic_cast<Object*>(belief->Pointer);
	Creature*            other = dynamic_cast<Creature*>(object);
	CreatureDesiresTried otherDesiresTried;
	CREATURE_DESIRES     desire = mind->FindBestGoalForActivityObject(belief, desires_tried);
	CreatureBelief*      otherBelief = other->mind->AddBeliefAboutObject(other, this);
	CREATURE_DESIRES     otherDesire = other->mind->FindBestGoalForActivityObject(otherBelief, otherDesiresTried);
	if (desire < NUM_CREATURE_DESIRES)
	{
		if (desire == CREATURE_DESIRE_ANGER)
		{
			ForceActivityAndDecideAction(CREATURE_DESIRE_ANGER, belief);
			return true;
		}
		if (otherDesire == CREATURE_DESIRE_ANGER)
		{
			float anger = mind->CalculateDesirabilityOfProposedActivity(otherDesire, other);
			float fear = mind->CalculateDesirabilityOfProposedActivity(CREATURE_DESIRE_FEAR, other);
			if (fear < anger)
			{
				ForceActivityAndDecideAction(CREATURE_DESIRE_ANGER, belief);
				return true;
			}
			ForceActivityAndDecideAction(CREATURE_DESIRE_FEAR, belief);
			return true;
		}
		if (desire == CREATURE_DESIRE_FEAR)
		{
			if (otherDesire == desire && IsDominantCreature(other))
			{
				desires_tried.Push(CREATURE_DESIRE_FEAR);
				return DecideToRespondToCreature(belief, desires_tried);
			}
			ForceActivityAndDecideAction(CREATURE_DESIRE_FEAR, belief);
			return true;
		}
		ForceActivityAndDecideAction(desire, belief);
		return true;
	}
	return false;
}

int Creature::RespondToGeneralRequest(Creature* requester)
{
	if (mind->agenda.CurrentPlan.creature_action == CREATURE_DEAD ||
	    mind->agenda.CurrentPlan.creature_action == CREATURE_DEAD_FOREVER)
	{
		return 1;
	}
	if (requester != NULL && ((requester->Flags ^ Flags) & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
	{
		return 1;
	}
	if (mind->agenda.SubActionAgenda.Partner == requester)
	{
		return 2;
	}
	return mind->agenda.SubActionAgenda.Partner != NULL ? 1 : 3;
}

int Creature::RespondToRequestToFight(Creature* requester)
{
	float ratio = GetHeight() / requester->GetHeight();
	if (ratio >= 0.5f && ratio <= 2.0f)
	{
		int response = RespondToGeneralRequest(requester);
		return response == 3 ? 0 : response;
	}
	return 1;
}

int Creature::RespondToRequestToPlay(Creature* requester)
{
	int response = RespondToGeneralRequest(requester);
	if (response != 3)
	{
		return response;
	}
	if (CreatureForcedAction::InProgress)
	{
		return 0;
	}
	CREATURE_DESIRES desires[4] = {CREATURE_DESIRE_TO_PLAY, CREATURE_DESIRE_TO_BE_FRIENDS, CREATURE_DESIRE_FEAR,
	                               CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = CREATURE_DESIRES(NUM_CREATURE_DESIRES);
	float            bestValue = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		float value = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (value > bestValue)
		{
			bestValue = value;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_TO_PLAY || bestDesire == CREATURE_DESIRE_TO_BE_FRIENDS)
	{
		return 0;
	}
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_PLAY, NULL, NULL, 0);
	return 1;
}

int Creature::RespondToRequestToLearnFromFriend(Creature* requester)
{
	int response = RespondToGeneralRequest(requester);
	if (response != 3)
	{
		return response;
	}
	if (CreatureForcedAction::InProgress)
	{
		return 0;
	}
	CREATURE_DESIRES desires[3] = {CREATURE_DESIRE_CURIOSITY, CREATURE_DESIRE_FEAR, CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = CREATURE_DESIRES(NUM_CREATURE_DESIRES);
	float            bestValue = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		float value = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (value > bestValue)
		{
			bestValue = value;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_CURIOSITY)
	{
		return 0;
	}
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_BE_FRIENDS, NULL, NULL, 0);
	return 1;
}

int Creature::RespondToRequestToBeFriends(Creature* requester)
{
	int response = RespondToGeneralRequest(requester);
	if (response != 3)
	{
		return response;
	}
	if (CreatureForcedAction::InProgress)
	{
		return 0;
	}
	CREATURE_DESIRES desires[3] = {CREATURE_DESIRE_TO_BE_FRIENDS, CREATURE_DESIRE_FEAR, CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = CREATURE_DESIRES(NUM_CREATURE_DESIRES);
	float            bestValue = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		float value = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (value > bestValue)
		{
			bestValue = value;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_TO_BE_FRIENDS)
	{
		return 0;
	}
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_BE_FRIENDS, NULL, NULL, 0);
	return 1;
}
