#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "GestureConstants.h"
#include "CreatureAttitudeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_current_time */
#include <Lionhead/LH3DLib/development/PhysOb.h>   /* For PhysOb::MaximumVelocity */

#include "Camera.h"
#include "CameraModeNew3.h"
#include "ControlHand.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GestureSystem.h"
#include "GestureSystemPacketData.h"
#include "HandPhysicsInfo.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Landscape.h"
#include "Packet.h"
#include "PhysicsObject.h"
#include "PSysGlobal.h"

#define INTERFACE_TIME_PER_TURN  100
#define INTERFACE_TAP_TIME       225
#define INTERFACE_MAX_FAKE_TURNS 5

inline uint32_t GInterface::GetDelayTime() const
{
	uint32_t time = LH3DTech::g_current_time - DelayStartTime;
	uint32_t limit =
		(GGame::g_game->data.GetGameTurn() + 1) * INTERFACE_TIME_PER_TURN - DelayStartTurn * INTERFACE_TIME_PER_TURN;
	if (time >= limit)
	{
		time = limit;
	}
	return time;
}

bool32_t GInterface::InterfaceActionStateLockedSelect()
{
	if (flags.ApplyLockOff)
	{
		Object* object = Collide.GetObjectA();
		if (object == NULL)
		{
			InterfaceActionForceToNormal();
		}
		flags.Flags = 0;
		flags.Locked = 1;
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		return InterfaceActionStateWaitForSelectLockOff();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedSelect()
{
	Object* object = Collide.GetObjectA();
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		object->NetworkUnfriendlyEndLockedSelect();
		GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	}
	PSysGlobal::StopMultiPickup(status);
	return true;
}

bool32_t GInterface::InterfaceActionStateUsingRecSystem()
{
	bool32_t result = true;
	if (flags.SelectLockOff || flags.ApplyLockOff)
	{
		flags.Flags = 0;
		StopUsingRSystem();
		bool32_t actionResult;
		switch (ActionState)
		{
		default:
			actionResult = InterfaceActionStateNormal();
			ResetActionState();
			break;
		case INTERFACE_ACTION_STATE_USING_CONT_REC_SYSTEM:
			actionResult = InterfaceActionHandObjectApplyToObject();
			ResetActionState();
			break;
		case INTERFACE_ACTION_STATE_USING_REC_SYSTEM:
			actionResult = InterfaceActionHandObjectApplyToPos();
			ResetActionState();
			break;
		}
		result = actionResult;
	}
	return result;
}

bool32_t GInterface::InterfaceActionStateCleanRSystem()
{
	flags.Flags = 0;
	StopUsingRSystem();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLocked()
{
	Object* object = Collide.GetObjectA();
	if (object == NULL)
	{
		return false;
	}
	if (object->IsInHandInteract())
	{
		SetActionState(INTERFACE_ACTION_STATE_LOCKED_SELECT);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForGive()
{
	if (!flags.WaitForGive)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanGive()
{
	flags.ClearWaitForGive();
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOff()
{
	Object* object = Collide.GetObjectA();
	if (object == NULL)
	{
		return false;
	}
	if (object->IsInHandInteract() && object->IsReadyForNetworkUnfriendlyEndLockedSelect() == true)
	{
		InterfaceActionEndLockedSelect(object);
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF_COMPLETION);
		return true;
	}
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF);
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOffCompletion()
{
	Object* object = Collide.GetObjectA();
	if (object == NULL)
	{
		return false;
	}
	if (!object->IsInHandInteract())
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLandscape()
{
	if (flags.SelectLockOff)
	{
		flags.SelectLockOff = 0;
		flags.Select = 0;
	}
	if (flags.ApplyLockOff)
	{
		flags.ApplyLockOff = 0;
		flags.Apply = 0;
	}
	if (flags.IsSelect() || flags.IsApply())
	{
		return HAND_STATE_GRIP_LANDSCAPE;
	}
	flags.Flags = 0;
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForPlaceInHand()
{
	Object* object = Collide.GetObjectA();
	if (object == NULL)
	{
		return false;
	}
	if (object->IsInMagicHand())
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFighting()
{
	Object*         object = Collide.GetObjectA();
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (IsMyCreatureFighting() && mode && mode->HasFight)
	{
		if (flags.IsSelect())
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, (PACKET_TYPE)0x23, false);
			}
			return InterfaceActionSelectInterfacePosToFight(Collide.GetPos());
		}
		if (flags.IsApply())
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, (PACKET_TYPE)0x22, true);
			}
			return InterfaceActionApplyInterfacePosToFight(Collide.GetPos());
		}
	}
	else
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToPos()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object == NULL)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		unsigned long start = flags.field_0xc;
		GGame::g_game->SetPacket((PACKET_TYPE)0x1a, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - start));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	GetGesturePacketData()->SetCastPosition(Collide.GetPos());
	if (Collide.GetPos().InBounds() && object->ValidToApplyThisToMapCoord(status, Collide.GetPos()) == 1)
	{
		return InterfaceActionHandObjectApplyToPos();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedApply()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		unsigned long start = flags.field_0xc;
		GGame::g_game->SetPacket((PACKET_TYPE)0x1a, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - start));
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToObject()
{
	if (flags.ApplyLockOff)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (object == NULL)
		{
			return false;
		}
		unsigned long start = flags.field_0xc;
		GGame::g_game->SetPacket((PACKET_TYPE)0x1a, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - start));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return InterfaceActionHandObjectApplyToObject();
}

bool32_t GInterface::InterfaceActionStateCleanApplyRelease()
{
	CHand* renderHand = hand.Get();
	if (renderHand && renderHand->CurrentState == HAND_STATES_HOLDING)
	{
		renderHand->HandStates.named.holding->InThrow = false;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyReleaseNoAction()
{
	if (flags.ApplyLockOff)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyRelease()
{
	if (flags.ApplyLockOff)
	{
		MapCoords pos = Collide.GetPos();
		Object*   object = status->GetFirstObjectInCurrentHand();
		if (pos.InBounds() && object && object->ValidToApplyThisToMapCoord(status, pos) && InInfluence)
		{
			LHPoint* throwVelocity = &GGame::g_game->MyInterface()->GetRenderHand()->HandPhysics.ThrowVelocity;
			Object*  held = GGame::g_game->MyInterface()->GetRenderHand()->HeldObject;
			if (held)
			{
				if (PhysicsObject::PredictionActive)
				{
					PhysicsObject::PredictionPhysOb.DeInitialise();
				}
				PhysicsObject::PredictionActive = true;
				PhysicsObject::PredictionObject = held;
				PhysicsObject::PredictionPhysOb.Initialise(held->Game3dObject, held->GetScale());
				held->SetUpPhysOb(&PhysicsObject::PredictionPhysOb);
				PhysicsObject::PredictionPhysOb.AngularVelocity =
					PhysicsObject::PredictionPhysOb.InertiaTensor * throwVelocity[1];
				PhysicsObject::PredictionPhysOb.Velocity = throwVelocity[0];
				float speedSq = PhysicsObject::PredictionPhysOb.Velocity.GetNormeSq();
				if (speedSq > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
				{
					PhysicsObject::PredictionPhysOb.Velocity.SetLength(PhysOb::MaximumVelocity);
				}
				bool thrown = speedSq > 1.0f;
				PhysicsObject::PredictionPhysOb.AdjustToGroundLevel(true, !held->IsAnyKindOfTree() && !thrown);
				long turns = PacketLatency / INTERFACE_TIME_PER_TURN;
				PhysicsObject::UpdateFakeObject(min(turns, INTERFACE_MAX_FAKE_TURNS));
				HandPhysicsInfo info;
				LHMatrix        matrix;
				PhysicsObject::PredictionPhysOb.FillPositionMatrixGameFriendly(matrix);
				info.HandPos = matrix.GetPos();
				info.ThrowVelocity = PhysicsObject::PredictionPhysOb.Velocity;
				info.ThrowAngularVelocity = PhysicsObject::PredictionPhysOb.AngularVelocity;
				PhysicsObject::PredictionPhysOb.Matrix.GetYXZ(&info.HandAngles.y, &info.HandAngles.x, &info.HandAngles.z);
				GGame::g_game->SetPacket((PACKET_TYPE)0x4d, info);
				return InterfaceActionApplyHandObjectToMapCoord();
			}
		}
		else
		{
			InterfaceActionStateCleanApplyRelease();
		}
		return InterfaceActionApplyHandObjectToMapCoord();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateNormal()
{
	ResetActionState();
	if (flags.Flags == 0)
	{
		return true;
	}
	if (flags.SelectLockOff || flags.ApplyLockOff)
	{
		flags.Flags = 0;
		return true;
	}
	if (!GGame::g_game->Paused)
	{
		if (flags.RSystemInProgress == 1)
		{
			return true;
		}
		if (flags.DoubleApply == 1)
		{
			InterfaceActionDoubleApply();
			return true;
		}
		if (flags.IsSelect())
		{
			return InterfaceActionSelect();
		}
		if (flags.IsApply())
		{
			InterfaceActionApply();
			return true;
		}
		if (flags.Drop == 1)
		{
			InterfaceActionDrop();
			return true;
		}
	}
	else if (flags.LockFlags == 0 && flags.IsSelect())
	{
		InterfaceActionSetLandscapeMovement();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForHandPluck()
{
	Object*  object = Collide.GetObjectA();
	uint32_t time = GetDelayTime();
	if (object == NULL)
	{
		return false;
	}
	bool32_t inPhysics = (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	                     !(object->GameThing::Flags & GAME_THING_FLAG_PSYS_FLYING);
	if (field_0x450 && time >= INTERFACE_TAP_TIME && hand.Get()->HeldObject == NULL)
	{
		hand.Get()->Tugging = false;
	}
	if (!(inPhysics ? time >= INTERFACE_TAP_TIME : hand.Get()->HasPluckedObject()))
	{
		if (flags.ApplyLockOff)
		{
			StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
			if (hand.Get()->HeldObject)
			{
				hand.Get()->ThrowObject();
			}
			if (time <= INTERFACE_TAP_TIME)
			{
				InterfaceActionTappedObject(object);
			}
			flags.Flags = 0;
			ResetActionState();
		}
		return true;
	}
	if (InterfaceActionPlaceInHand(object) == true)
	{
		StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
		if (!object->IsLiving())
		{
			StartImmersion(IMMERSION_EFFECT_TYPE_UPROOT, IMM_EFFECT_DONT_CHANGE);
		}
		return true;
	}
	flags.Flags = 0;
	ResetActionState();
	hand.Get()->ThrowObject();
	StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
	return true;
}

bool32_t GInterface::InterfaceActionStateBubbleGrip()
{
	if (flags.ApplyLockOff)
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForStartLockedSelect()
{
	Object*  object = Collide.GetObjectA();
	uint32_t time = GetDelayTime();
	if (object == NULL)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		InterfaceActionTappedObject(object);
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
		return true;
	}
	if (time > INTERFACE_TAP_TIME)
	{
		InterfaceActionStartLockedSelect(object);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForDelayOnLeashSupply()
{
	uint32_t time = GetDelayTime();
	if (time > INTERFACE_TAP_TIME)
	{
		if (flags.LockFlags == 0 || flags.LandscapeLocked)
		{
			flags.Apply = 1;
		}
		flags.field_0x10_0 = 1;
		if (status->ObjectHeldInHand())
		{
			return InterfaceActionApplyObjectInHand();
		}
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	if (flags.ApplyLockOff)
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLeashInteract()
{
	GameThingWithPos* object = status->LeashStatus->GetObjectAttachedTo();
	if (object == NULL)
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
		return true;
	}
	if (flags.ApplyLockOff)
	{
		LHPoint handPos = hand.Get()->GetPos();
		LHPoint objectPos;
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, objectPos);
		float length = (handPos - objectPos).GetNorme();
		if (object->Get2DRadius() * 2.0f >= length)
		{
			length = object->Get2DRadius() * 2.0f;
		}
		GGame::g_game->SetPacket((PACKET_TYPE)0x3e, length);
		MapCoords& castPos = Collide.GetPos();
		if (!castPos.IsZero())
		{
			GGame::g_game->SetPacket((PACKET_TYPE)0x5e, castPos);
		}
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightSelect()
{
	if (flags.SelectLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightApply()
{
	if (flags.ApplyLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}
