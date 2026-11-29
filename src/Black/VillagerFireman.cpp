#include "GameTimeConstants.h"
#include "VillagerStates.h"
#include "Villager.h"

#include "EffectValues.h"
#include "FireEffect.h"
#include "VillagerStateTableInfo.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "MapCoords.h"
#include "Rand.h"
#include "Utils.h"
#include "Town.h"

const float VillagerFireBeatingEffect = -8.0f;

bool32_t Villager::DecideHowToPutOutFire(FireEffect* param_1)
{
	MapCoords pos;
	fire_effect = param_1->GetNearestFireTo(Pos);
	if (fire_effect != NULL && GetFireFightingPos(fire_effect, &pos))
	{
		SetupMoveAroundFire(pos, VILLAGER_STATE_PUT_OUT_FIRE_BY_BEATING);
		return true;
	}
	return false;
}

float __stdcall GetViaPoint(const MapCoords& a, const MapCoords& b, const MapCoords& c, float f1, MapCoords& out,
                            float f2, bool* p1, bool* p2, float f3)
{
	return 0.0f;
}

void Villager::FUN_0075a760() {}

bool32_t Villager::SetupMoveAroundFire(const MapCoords& pos, VILLAGER_STATES state)
{
	if (SetTopState(VILLAGER_STATE_MOVE_AROUND_FIRE) == 1)
	{
		FirePos.Init(pos);
		SetState(LIVING_ACTION_INDEX_PREVIOUS, state);
		if (state == VILLAGER_STATE_ARRIVES_AT_WORSHIP_SITE_FOR_WORSHIP)
		{
			if (GetTown())
			{
				GetTown()->AddVillagerOnWayToWorshipSite(this);
				Flags |= 0x10;
			}
		}
		return true;
	}
	return false;
}

bool32_t Villager::MoveAroundFire()
{
	return true;
}

bool32_t Villager::GetFireFightingPos(FireEffect* param_1, MapCoords* param_2)
{
	if (param_1 != NULL)
	{
		Object* object = param_1->GetObjectA();
		if (object != NULL)
		{
			MapCoords centre;
			param_1->GetFireCentre(&centre);
			float angle = GUtils::Get3DAngleFromXZ(centre, Pos);
			float radius = object->Get2DRadius() > param_1->GetSafeFireRadius() ? object->Get2DRadius()
			                                                                    : param_1->GetSafeFireRadius();
			radius = Get2DRadius() + radius;
			radius = GAME_FLOAT_RAND(307, 1.0f) + radius;
			*param_2 = object->Pos + GUtils::GetPosFromAngle(angle, radius);
			return true;
		}
	}
	return false;
}

bool32_t Villager::AreWeAtFireFightingPos(FireEffect* fire, float extra_distance)
{
	if (fire != NULL)
	{
		Object* object = fire->GetObjectA();
		if (object != NULL)
		{
			float distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
			float radius =
				object->Get2DRadius() > fire->GetSafeFireRadius() ? object->Get2DRadius() : fire->GetSafeFireRadius();
			radius = Get2DRadius() + radius;
			if (distance > radius && distance < radius + extra_distance)
				return true;
		}
	}
	return false;
}

bool32_t Villager::PutOutFireByBeating()
{
	if (AreWeAtFireFightingPos(fire_effect, 2.0f))
	{
		if (!LookAtObject(fire_effect->GetObjectA(), 2) || !IsReadyForNewAnimation(1))
			return true;
		if (fire_effect != NULL && fire_effect->IsAboveReactionTemperature() && fire_effect->IsAvailable())
		{
			if (fire_effect->GetObjectA() == NULL)
				return false;
			EffectValues values(EFFECT_TYPE_BURN, VillagerFireBeatingEffect, NULL, 1.0f, NULL);
			FireEffect::ApplyEffectToFireEffectIfNecessary(fire_effect->GetObjectA(), values);
			return true;
		}
	}
	else
	{
		MapCoords pos;
		if (GetFireFightingPos(fire_effect, &pos))
		{
			SetupMoveAroundFire(pos, VILLAGER_STATE_PUT_OUT_FIRE_BY_BEATING);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::IsValidFire(FireEffect* fire_effect)
{
	FOREACH_LH_LIST_HEAD(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (fire == fire_effect)
			return true;
	}
	return false;
}

bool32_t Villager::EnterPutOutFire(unsigned char param_1, unsigned char param_2)
{
	if (!IsStateEntryFunctionSameAs(param_1, param_2))
	{
		if (fire_effect != NULL)
		{
			if (!IsValidFire(fire_effect))
			{
				fire_effect = NULL;
			}
			else if (fire_effect->IsAvailable() && reaction.Get() != NULL && !reaction->ShuttingDown)
			{
				FireEffect* head = fire_effect->GetFirstCaused();
				for (LHLinkedNode<Villager*>* node = head->Firemen.GetStart(); node != NULL; node = node->next.Get())
				{
					if (node->payload == this)
						return false;
				}
				fire_effect->AddFireman(this);
				return true;
			}
		}
		if (GVillagerStateTableInfo::Infos[param_1].isReactiveState)
			StopReacting();
		return false;
	}
	return true;
}

bool32_t Villager::ExitPutOutFire(unsigned char param_1)
{
	if (!IsStateExitFunctionSameAs(param_1))
	{
		if (fire_effect != NULL)
		{
			FireEffect* head = fire_effect->GetFirstCaused();
			for (LHLinkedNode<Villager*>* node = head->Firemen.GetStart(); node != NULL; node = node->next.Get())
			{
				if (node->payload == this)
				{
					fire_effect->RemoveFireman(this);
					goto removed;
				}
			}
			fire_effect = NULL;
			return true;
		}
	removed:
		fire_effect = NULL;
		Town* town = GetTown();
		if (town != NULL && town->VillagersOnWayToWorshipSite.IsThisInList(this))
			town->RemoveVillagerOnWayToWorshipSite(this);
	}
	ExitReaction(param_1);
	return true;
}

bool32_t Villager::EnterOnFire(unsigned char param_1, unsigned char param_2)
{
	if (fire_effect != NULL && fire_effect->IsAvailable())
	{
		FireEffect* head = fire_effect->GetFirstCaused();
		for (LHLinkedNode<Villager*>* node = head->Firemen.GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload == this)
				return false;
		}
		fire_effect->AddFireman(this);
	}
	return true;
}

bool32_t Villager::ExitOnFire(unsigned char param_1)
{
	if (fire_effect != NULL)
	{
		FireEffect* head = fire_effect->GetFirstCaused();
		for (LHLinkedNode<Villager*>* node = head->Firemen.GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload == this)
			{
				fire_effect->RemoveFireman(this);
				fire_effect = NULL;
				return true;
			}
		}
		fire_effect = NULL;
	}
	return true;
}

bool32_t Villager::PutOutFireWithWater()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::GetWaterToPutOutFire()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

void Villager::StopFireFighting()
{
	if (fire_effect != NULL)
	{
		if (GetFinalState() == VILLAGER_STATE_MOVE_AROUND_FIRE)
		{
			uint32_t state = GVillagerStateTableInfo::Infos[action.states[LIVING_ACTION_INDEX_PREVIOUS]].ReturnState;
			if (VillagerStateTableEntry::StateTable[state].ExitState == &Villager::ExitPutOutFire)
				state = VILLAGER_STATE_DECIDE_WHAT_TO_DO;
			if (fire_effect != NULL)
			{
				fire_effect->RemoveFireman(this);
				fire_effect = NULL;
			}
			if (action.states[LIVING_ACTION_INDEX_TOP] == VILLAGER_STATE_MOVE_AROUND_FIRE)
			{
				SetTopState(state);
			}
			else
			{
				CallExitStateFunction(state);
				action.SetState(LIVING_ACTION_INDEX_FINAL, state);
				action.SetState(LIVING_ACTION_INDEX_PREVIOUS, 0);
			}
			bool32_t (Villager::*exit_state)(uint8_t) =
				VillagerStateTableEntry::StateTable[action.states[LIVING_ACTION_INDEX_TOP]].ExitState;
			if (exit_state == &Villager::ExitPutOutFire && action.states[LIVING_ACTION_INDEX_PREVIOUS] == 0)
			{
				SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			}
		}
		else
		{
			fire_effect->RemoveFireman(this);
			fire_effect = NULL;
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		}
	}
}

void Villager::SetupOnFire(FireEffect* new_fire_effect)
{
	if (!(((GameThingWithPos*)this)->Flags & 0x44) && IsAvailable() && (status & 1) != 1)
	{
		StorePreviousState();
		FirePos.Init(*GetDestPos());
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		fire_effect = new_fire_effect;
		SetTopState(VILLAGER_STATE_ON_FIRE);
	}
}

bool32_t Villager::OnFire()
{
	if (GetFireEffect() == NULL)
		return FinishBeingOnFire();
	MapCoords pos;
	if (fire_effect != NULL)
	{
		if (fire_effect->GetObjectA() == NULL)
			return false;
		float       distance;
		bool32_t    on_fire = GetFireEffect()->IsOnFire();
		FireEffect* fire = fire_effect;
		if (on_fire)
		{
			float random = GAME_FLOAT_RAND(616, 10.0f);
			distance = fire->GetMaxFireRadius() + random;
		}
		else
		{
			float fire_distance = GUtils::GetDistanceInMetres(Pos, fire->GetObjectA()->Pos);
			if (fire->GetMaxFireRadius() < fire_distance)
				return FinishBeingOnFire();
			float radius = fire_effect->GetFireRadius();
			distance = GAME_FLOAT_RAND(626, fire_effect->GetMaxFireRadius() - radius + 1.0f) + radius;
		}
		GetFleeingPositionFromStationaryObject(&pos, fire_effect->GetObjectA(), distance);
	}
	else
	{
		if (!GetFireEffect()->IsOnFire())
			return FinishBeingOnFire();
		float angle = GAME_FLOAT_RAND(637, 6.2831855f);
		float radius = GAME_FLOAT_RAND(638, 6.0f) + 4.0f;
		pos = Pos + GUtils::GetPosFromAngle(angle, radius);
	}
	SetupMoveToWithHug(pos, VILLAGER_STATE_ON_FIRE);
	if (action.states[LIVING_ACTION_INDEX_PREVIOUS] == 0)
		SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::FinishBeingOnFire()
{
	Pos.Set(&FirePos);
	PopFromPrevious();
	return true;
}

bool32_t Villager::IsFireMan()
{
	uint8_t state = GetFinalState();
	return VillagerStateTableEntry::StateTable[state].ExitState == &Villager::ExitPutOutFire ||
	       state == VILLAGER_STATE_REACT_TO_FIRE;
}
