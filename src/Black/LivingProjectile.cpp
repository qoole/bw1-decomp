#include "GameTimeConstants.h"
#include "Animal.h"
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "Villager.h"

#include "Creature.h"
#include "Dance.h"
#include "DanceInfo.h"
#include "DanceGroup.h"
#include "GroupBehaviour.h"
#include "PhysicsObject.h"
#include "Town.h"
#include "TownInfo.h"
#include "Utils.h"

void Living::AddToDanceGroup(DanceGroup* group)
{
	if (group)
	{
		dance_group = group;
		DanceIndex = group->Dancers.count;
		group->Dancers.AddToEnd(this);
	}
}

void Living::RemoveFromDance(bool32_t is_worshipping)
{
	if (dance_group.Get() != NULL)
	{
		dance_group->behaviour->NumDancers--;
		if (dance_group->Proportion.Fixed)
		{
			dance_group->NumDancersAssigned--;
		}
		dance_group->Dancers.Remove(this);
		dance_group->ReassignIndices();
		dance_group = NULL;
	}
}

void Living::CalculateDancePosition(const MapCoords& centre, MapCoords* pos)
{
	GroupBehaviour::CalculateDancePosition(centre, pos, dance_group.Get(), DanceIndex);
}

bool32_t Living::PerformDance(const MapCoords& centre, uint8_t end_state, unsigned long kind)
{
	MapCoords target;
	CalculateDancePosition(centre, &target);
	GUtils::GetDistanceInMetres(centre, target);
	float distance = GUtils::GetDistanceInMetres(&Pos, &target);
	switch (kind)
	{
	case DANCE_GROUP_MOVEMENT_KIND_FACE_IN:
		SetGameAngle(dance_group->GetAngleFromPosToGroupCentre(Pos));
		break;
	case DANCE_GROUP_MOVEMENT_KIND_FACE_OUT: {
		float angle = dance_group->GetAngleFromPosToGroupCentre(Pos) + GAME_ANGLE_HALF_TURN;
		if (angle > GAME_ANGLE_FULL_TURN)
		{
			angle -= GAME_ANGLE_FULL_TURN;
		}
		SetGameAngle(angle);
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_FACE_DIRECTION: {
		DanceGroup* group = dance_group.Get();
		float       angle = group->behaviour->GetAngle() + group->Action.Param2;
		if (angle > TWO_PI)
		{
			angle -= TWO_PI;
		}
		SetGameAngle(GUtils::ConvertAngle3DToGame(angle));
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_SHAPE:
		if (distance == 0.0f)
		{
			float angle = dance_group->Angle + GAME_ANGLE_HALF_TURN;
			if (angle > GAME_ANGLE_FULL_TURN)
			{
				angle -= GAME_ANGLE_FULL_TURN;
			}
			SetGameAngle(angle);
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_LOOK_AT:
		ReactionObject = dance_group->GetGroup(dance_group->Action.Param1.Integer)->Dancers.GetHead();
		LookAtObject(ReactionObject.Get(), 1);
		break;
	case DANCE_GROUP_MOVEMENT_KIND_SPIN_AROUND:
		SpinAround();
		break;
	case DANCE_GROUP_MOVEMENT_KIND_IMPRESSED: {
		Villager* villager = dynamic_cast<Villager*>(this);
		if (villager != NULL)
		{
			Town* town = villager->GetTown();
			if (town != NULL)
			{
				GameThingWithPos* leader = dance_group->Dancer != NULL ? dance_group->Dancer->Target : NULL;
				if (leader != NULL)
				{
					GPlayer* player = leader->GetPlayer();
					if (player != NULL)
					{
						Creature* creature = leader->CastCreature();
						if (creature != NULL)
						{
							float impressiveness =
								dance_group->Dancer != NULL
									? dance_group->Dancer->GetInfo()->Impressiveness * creature->GetImpressiveSize()
									: 0.0f;
							float population_scale =
								(((const GTownInfo*)town->info.Get())->PopulationForUnmodifiedBelief +
							     LIVING_DANCE_POPULATION_EPSILON) /
								((float)town->stats.GetPopulation() + LIVING_DANCE_POPULATION_EPSILON);
							town->belief.AddToBelief(player, impressiveness * population_scale, villager, true,
							                         GUIDANCE_ALIGNMENT_GOOD);
						}
					}
				}
			}
		}
		break;
	}
	}
	if (distance > 0.0f)
	{
		Villager* villager = dynamic_cast<Villager*>(this);
		if (villager != NULL)
		{
			if (distance > LIVING_DANCE_HUG_DISTANCE)
			{
				villager->SetupMoveToWithHug(target, end_state);
			}
			else
			{
				villager->SetupMoveToPos(target, (VILLAGER_STATES)end_state);
			}
			villager->action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_MOVE_TO_DANCE_POS);
		}
		else
		{
			SetupMoveToPos(target, end_state);
		}
		MoveToPos();
	}
	return true;
}

PhysicsObject* Living::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity, GInterfaceStatus* status,
                                                 Object* thrower, bool32_t dont_replant)
{
	if (IsDancing())
	{
		RemoveFromDance(true);
	}
	if (GetTopState() != VILLAGER_STATE_IN_HAND)
	{
		StorePreviousState();
	}
	PhysicsObject* physics_object =
		Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics_object != NULL)
	{
		if ((physics_object->Flags & PHYSICS_OBJECT_FLAG_LANDED) == 0 && physics_object->object == this)
		{
			SetTopState(VILLAGER_STATE_FLYING);
		}
	}
	else
	{
		EndPhysics(NULL, true);
	}
	return physics_object;
}

PhysicsInitialisation Living::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                Object* thrower, bool dont_replant, GInterfaceStatus* status)
{
	if (GetTopState() != VILLAGER_STATE_FLYING)
	{
		if (GetTopState() != VILLAGER_STATE_IN_HAND)
		{
			StorePreviousState();
		}
		if (SetTopState(VILLAGER_STATE_FLYING) != LIVING_SET_STATE_SUCCESS)
		{
			return PhysicsInitialisation(NULL, false);
		}
	}
	return Object::InitialisePhysics(velocity, angular_velocity, thrower, dont_replant, status);
}

PhysicsObject* Villager::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
                                                   GInterfaceStatus* status, Object* thrower, bool32_t dont_replant)
{
	PhysicsObject* physics_object =
		Living::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics_object == NULL ||
	    ((physics_object->Flags & PHYSICS_OBJECT_FLAG_LANDED) == 0 && physics_object->object == this))
	{
		SetVillagerDisciple(NULL, DiscipleOnPickUp, 0);
	}
	return physics_object;
}

PhysicsInitialisation Villager::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                  Object* thrower, bool dont_replant, GInterfaceStatus* status)
{
	CreateDroppedResource((LHPoint*)&velocity, (LHPoint*)&angular_velocity, NULL);
	return Living::InitialisePhysics(velocity, angular_velocity, thrower, dont_replant, status);
}

PHYSICS_CONSTANTS_TYPE Villager::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_VILLAGER;
}

PHYSICS_CONSTANTS_TYPE Animal::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ANIMAL;
}

Object* Animal::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	uint32_t fall_side = FALL_SIDE_NOT_FALLEN;
	if (physics_object != NULL)
	{
		if (physics_object->Physics.OldMatrix._12 > FALL_SIDE_TILT_MIN_SINE)
		{
			fall_side = FALL_SIDE_RIGHT;
		}
		else if (physics_object->Physics.OldMatrix._12 < -FALL_SIDE_TILT_MIN_SINE)
		{
			fall_side = FALL_SIDE_LEFT;
		}
		else
		{
			fall_side = FALL_SIDE_FLAT;
		}
		float angle = angle_correct(heading_from_direction_vector(physics_object->Physics.Matrix.GetVectorZ()) + PI_F);
		SetYAngle(angle);
	}
	Object* result = Object::EndPhysics(physics_object, insert_back_into_map);
	Pos.altitude = 0.0f;
	StatusFallSide = fall_side;
	if (GetLife() <= 0.0f)
	{
		bool32_t was_dying = StatusDying == true;
		SetDying();
		StatusFallSide = fall_side;
		if (was_dying)
		{
			SetTopState(ANIMAL_STATE_DEAD);
		}
	}
	else
	{
		SetTopState(ANIMAL_STATE_LANDED);
	}
	return result;
}
