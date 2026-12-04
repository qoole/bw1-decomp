#include "GameTimeConstants.h"
#include "GestureSectorConstants.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For Atan2Positive, NEW */

#include "Citadel.h"          /* For class Citadel */
#include "ControlHand.h"      /* For class CHand */
#include "Game.h"             /* For class GGame */
#include "GameInfo.h"         /* For class GGameInfo */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "GestureSystem.h"    /* For class GestureSystem */
#include "Influence.h"        /* For class Influence */
#include "Interface.h"        /* For class GInterface */
#include "Landscape.h"        /* For class GLandscape */
#include "MapCoords.h"        /* For struct MapCoords */
#include "Object.h"           /* For class Object */
#include "PSysProcessInfo.h"  /* For struct PSysProcessInfo */
#include "PhysicsObject.h"    /* For class PhysicsObject */
#include "Player.h"           /* For class GPlayer */
#include "Reaction.h"         /* For class Reaction */
#include "SoundGuidance.h"    /* For class GGuidance */
#include "Spell.h"            /* For class Spell */
#include "SpellSeed.h"        /* For class SpellSeed */
#include "VirtualInfluence.h" /* For class GVirtualInfluence */

GInterfaceStatus::GInterfaceStatus()
{
	LeashStatus = NULL;
	SetToZero(NULL);
	LeashStatus = NEW(37) GLeashStatus();
	LeashStatus->InterfaceStatus = this;
	guidance = NEW(39) GGuidance();
	influence = NULL;
}

uint32_t GLeashStatus::GetSaveType()
{
	return GAME_THING_TYPE_GLEASH_STATUS;
}

const char* GInterfaceStatus::GetText()
{
	return "Interface Status";
}

uint32_t GInterfaceStatus::GetSaveType()
{
	return GAME_THING_TYPE_GPLAYER_INTERFACE_STATUS;
}

char* GInterfaceStatus::GetDebugText()
{
	return "InterfaceStatus:";
}

GInterfaceStatus::~GInterfaceStatus()
{
	delete guidance;
	delete influence;
}

void GInterfaceStatus::SetToZero(GInterface* gui)
{
	field_0x94.Set(0, 0);
	NewHandPos = ReportedHandPos = HandMoveStart = HandVelocity = HandDelta = LHPoint(0.0f, 0.0f, 0.0f);
	NumHands = 0;
	ObjectInteract = NULL;
	MultiPickupTicks = 0;
	UnlockValue = 0;
	CameraTurns = 0;
	HandSpeed = 0.0f;
	HandDirection = 0.0f;
	HandCurvature = 0.0f;
	HandSideSpeed = 0.0f;
	HandMoveDuration = 0;
	HandMoveTime = 0;
	LastSpellGained = SPELL_SEED_TYPE_NONE;
	LastSpellGainedTurn = 0;
	if (LeashStatus != NULL)
	{
		LeashStatus->SetToZero();
		LeashStatus->InterfaceStatus = this;
	}
	LastDroppedObject = NULL;
	LastPickedUpObject = NULL;
	MultiPickupPlayer = NULL;
	iface = gui;
}

void GInterfaceStatus::ToBeDeleted(bool32_t delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (LeashStatus != NULL)
	{
		LeashStatus->ToBeDeleted(false);
		LeashStatus = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
	iface = NULL;
}

void GInterfaceStatus::SetCameraAndHandToPointToCitadel()
{
	Citadel* citadel = GGame::g_game->GetPlayer(player_number)->GetCitadel();
	if (citadel != NULL)
	{
		LHPoint& focus = GetCameraFocus();
		GLandscape::ConvertMapCoordToLandscapePoint(citadel->Pos, focus);
		GetCameraPos() = LHPoint(focus.x, focus.y + INTERFACE_STATUS_CITADEL_CAMERA_OFFSET,
		                         focus.z + INTERFACE_STATUS_CITADEL_CAMERA_OFFSET);
		GetHandPos() = focus;
		HandMoveStart = focus;
	}
}

void GInterfaceStatus::SetPlayerNumber(uint8_t number)
{
	player_number = number;
}

GPlayer* GInterfaceStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}

bool32_t GInterfaceStatus::IsLocalPlayer()
{
	return GGame::g_game->MyInterface()->status == this;
}

void GInterfaceStatus::ProcessHandInfo()
{
	LHPoint previous_delta = HandDelta;
	HandDelta = NewHandPos - ReportedHandPos;
	HandDeltaSum += HandDelta;
	if (HandDeltaSum.GetNormSq() < 1.0f)
	{
		CameraTurns++;
	}
	else
	{
		CameraTurns = 0;
		HandDeltaSum.SetNull();
	}
	float   ticks_per_second = 1000.0f / (float)GameInfo.MillisecondsPerGameTurn;
	LHPoint velocity = HandDelta * ticks_per_second;
	LHPoint velocity_change = velocity - HandVelocity;
	velocity_change *= INTERFACE_STATUS_HAND_SMOOTHING;
	HandVelocity += velocity_change;
	LHPoint side(previous_delta.z, 0.0f, -previous_delta.x);
	float   side_length = 0.0f;
	if (side.x != 0.0f || side.z != 0.0f)
	{
		side_length = sqrt(side.z * side.z + side.x * side.x);
		float scale = 1.0f / side_length;
		side.x *= scale;
		side.z *= scale;
	}
	float side_delta = 0.0f;
	if (side_length != 0.0f)
	{
		side_delta = side.z * HandDelta.z + side.y * HandDelta.y + side.x * HandDelta.x;
	}
	HandSideSpeed +=
		(side_delta * ticks_per_second * ticks_per_second - HandSideSpeed) * INTERFACE_STATUS_HAND_SMOOTHING;
	HandSpeed = HandVelocity.GetNormSq();
	HandDirection = Atan2Positive(HandVelocity.x, HandVelocity.z);
	if (HandSpeed > INTERFACE_STATUS_MIN_HAND_SPEED)
	{
		HandCurvature = -HandSideSpeed / HandSpeed;
	}
	else
	{
		HandCurvature = 0.0f;
	}
	ReportedHandPos = NewHandPos;
}

void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& hand_point, const LHPoint& camera_pos,
                                  const LHPoint& camera_focus, uint8_t sequence)
{
	status->UpdateInfo(coords, hand_point, camera_pos, camera_focus, sequence);
}

void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& hand_point)
{
	status->UpdateHandInfo(coords, hand_point);
}

void GInterface::UpdateStatusInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	status->UpdateCameraInfo(camera_pos, camera_focus);
}

void GInterfaceStatus::UpdateInfo(const MapCoords& coords, const LHPoint& hand_point, const LHPoint& camera_pos,
                                  const LHPoint& camera_focus, uint8_t sequence)
{
	NewHandPos = *(const LHPoint*)&coords;
	Pos = coords;
	CameraPos = camera_pos;
	CameraFoc = camera_focus;
	HandSequence = sequence;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

void GInterfaceStatus::UpdateHandInfo(const MapCoords& coords, const LHPoint& hand_point)
{
	NewHandPos = *(const LHPoint*)&coords;
	Pos = coords;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

void GInterfaceStatus::UpdateCameraInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	CameraPos = camera_pos;
	CameraFoc = camera_focus;
}

void GInterfaceStatus::SetObjectInteract(Object* object)
{
	ObjectInteract = object;
	MultiPickupTicks = 0;
}

Object* GInterfaceStatus::GetFirstObjectInCurrentHand()
{
	GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
	if (hand != NULL && hand->NumObjects > 0)
	{
		return hand->GetObjectFromHand();
	}
	return NULL;
}

bool32_t GInterfaceStatus::CleanupHand(GMagicHand* hand)
{
	if (hand != NULL && hand->NumObjects == 0)
	{
		GMagicHand* current_hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
		if (hand == current_hand)
		{
			NumHands--;
			if (NumHands != 0)
			{
				GMagicHand* previous_hand = &magic_hand[NumHands - 1];
				if (previous_hand != NULL)
				{
					CleanupHand(previous_hand);
				}
			}
		}
	}
	return true;
}

Object* GInterfaceStatus::RemoveFromCurrentHand()
{
	GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
	if (hand == NULL)
	{
		return NULL;
	}
	if (hand->NumObjects == 0)
	{
		return NULL;
	}
	Object* object = hand->RemoveFromHand(this);
	if (object != NULL && GGame::g_game->MyInterface()->status == this)
	{
		GGame::g_game->gesture_system->Reset();
	}
	CleanupHand(hand);
	GInterfaceStatus* last_dropper = object->GetInterfaceStatusWhoLastDroppedMe();
	if (last_dropper != NULL)
	{
		last_dropper->LastDroppedObject = NULL;
	}
	LastDroppedObject = object;
	if (object != NULL)
	{
		object->ConsiderCreatureMimickingWhenObjectLands();
	}
	return object;
}

bool32_t GInterfaceStatus::AddToNewHand(Object* object)
{
	if (NumHands < INTERFACE_STATUS_MAX_HANDS)
	{
		NumHands++;
		GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
		if (hand == NULL)
		{
			NumHands--;
			return false;
		}
		return hand->AddToHand(object, this);
	}
	return false;
}

bool32_t GInterfaceStatus::IsSpaceInHands()
{
	GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
	if (NumHands >= 1)
	{
		return hand->NumObjects != MAGIC_HAND_MAX_OBJECTS;
	}
	return true;
}

bool32_t GInterfaceStatus::AddToCurrentHandArray(Object* object)
{
	if (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
	{
		Object* removed = PhysicsObject::RemoveObject(object, false, false);
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(object, REACTION_REACT_TO_FLYING_OBJECT);
		if (removed == NULL)
		{
			return false;
		}
		object = removed;
		if (object->IsAvailable() != true)
		{
			return false;
		}
	}
	else if (object->IsObjectInMap())
	{
		object->RemoveMapObject();
	}
	Reaction::DisableReactionsWhenInitiatorInHand(object);
	GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
	if (hand == NULL || hand->AddToHand(object, this) != true)
	{
		if (AddToNewHand(object) != true)
		{
			return false;
		}
	}
	GInterfaceStatus* last_picker = object->GetInterfaceStatusWhoLastPickedMeUp();
	if (last_picker != NULL)
	{
		last_picker->LastPickedUpObject = NULL;
	}
	LastPickedUpObject = object;
	MultiPickupPlayer = object->Pos.CalculateMostInfluentialPlayer();
	if (GGame::g_game->MyInterfaceStatus() == this)
	{
		GGame::g_game->gesture_system->Reset();
	}
	if (GGame::g_game->MyInterfaceStatus() == this)
	{
		GGame::g_game->MyInterface()->GetRenderHand()->SetHeldObject(object);
	}
	return true;
}

bool32_t GInterfaceStatus::RemoveObjectFromHands(Object* object)
{
	GMagicHand* hand = NumHands == 0 ? NULL : &magic_hand[NumHands - 1];
	if (hand != NULL)
	{
		for (int i = 0; i < NumHands; i++)
		{
			GMagicHand* h = &magic_hand[i];
			if (h->RemoveFromHand(object, this) == true)
			{
				CleanupHand(h);
				return true;
			}
		}
	}
	return false;
}

void GInterfaceStatus::Process()
{
	ProcessHandInfo();
	influence->Process();
	if (this == GGame::g_game->MyInterface()->status)
	{
		guidance->ProcessHeartBeatSFX();
	}
	if (ObjectInteract != NULL)
	{
		MultiPickupTicks++;
		if (ObjectInteract->IsAvailable() != true ||
		    (!ObjectInteract->IsCreature() &&
		     !(Influence::CalculatePlayerInfluence(MapCoords(ReportedHandPos), GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT,
		                                           true) > 0.0f)) ||
		    ObjectInteract->ProcessInInteract(this) != true)
		{
			ObjectInteract = NULL;
			MultiPickupTicks = 0;
			if (GGame::g_game->MyInterface()->status == this)
			{
				GGame::g_game->MyInterface()->InterfaceActionForceToNormal();
			}
		}
	}
	if (LastPickedUpObject != NULL && LastPickedUpObject->IsAvailable() != true)
	{
		LastPickedUpObject = NULL;
	}
	if (LastDroppedObject != NULL && LastDroppedObject->IsAvailable() != true)
	{
		LastDroppedObject = NULL;
	}
	ValidateHands();
	LeashStatus->Validate();
	ProcessHands();
}

void GInterfaceStatus::DebugText(int) {}

void GInterfaceStatus::ValidateHands()
{
	bool32_t invalid = false;
	for (uint32_t i = 0; i < NumHands; i++)
	{
		invalid |= magic_hand[i].Validate(this);
	}
	if (invalid)
	{
		TidyHands();
		if (this == GGame::g_game->MyInterface()->status)
		{
			if (GGame::g_game->MyInterface()->GetRenderHand()->HeldObject != NULL)
			{
				GGame::g_game->MyInterface()->GetRenderHand()->ThrowObject();
			}
		}
	}
}

void GInterfaceStatus::ProcessHands()
{
	bool32_t changed = false;
	for (uint32_t i = 0; i < NumHands; i++)
	{
		changed |= magic_hand[i].Process(this);
	}
	if (changed)
	{
		TidyHands();
	}
}

void GInterfaceStatus::TidyHands()
{
	for (int i = 0; i < NumHands;)
	{
		if (magic_hand[i].NumObjects == 0)
		{
			NumHands--;
			if (i < NumHands)
			{
				magic_hand[i] = magic_hand[i + 1];
				continue;
			}
		}
		i++;
	}
}

SpellSeed* GInterfaceStatus::GetSpellSeedInMagicHand()
{
	if (NumHands)
	{
		Object* object = GetFirstObjectInCurrentHand();
		if (object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
		    object->IsSpellSeed())
		{
			return (SpellSeed*)GetFirstObjectInCurrentHand();
		}
	}
	return NULL;
}

void GInterfaceStatus::PlaceObjectInMagicHand(Object* object)
{
	GetInterface()->PlaceObjectInMagicHand(object);
}

bool32_t GInterfaceStatus::IsHandReadyForObject()
{
	return IsSpaceInHands() && !(Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT);
}

GInterface* GInterfaceStatus::GetInterface()
{
	return iface;
}

void GInterfaceStatus::SetInterface(GInterface* gui)
{
	iface = gui;
}

MapCoords GInterfaceStatus::GetHandMapCoords()
{
	return MapCoords(ReportedHandPos);
}

void GInterfaceStatus::UpdateSpellInfo(Spell* spell, PSysProcessInfo* info)
{
	info->GesturePosition = ReportedHandPos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, info->InterfacePosition);
	info->CameraForwardUnitVector = CameraFoc - CameraPos;
	info->CameraForwardUnitVector.Normalise();
	info->HandVelocity = HandVelocity;
}

void GInterfaceStatus::SetLastSpellGained(SPELL_SEED_TYPE spell_seed_type)
{
	LastSpellGained = spell_seed_type;
	LastSpellGainedTurn = GGame::g_game->data.GameTurn;
}

SPELL_SEED_TYPE GInterfaceStatus::GetLastSpellGained()
{
	return LastSpellGained;
}

bool32_t GInterfaceStatus::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		uint32_t marker = INTERFACE_STATUS_SAVE_MARKER;
		file.WriteIt(marker);
		file.WriteIt(player_number);
		file.WriteIt(MultiPickupTicks);
		file.WriteIt(HandPhysics);
		magic_hand->Save(file);
		file.WriteIt(NumHands);
		file.WriteIt(field_0x94);
		file.WriteIt(UnlockValue);
		file.WriteIt(CameraTurns);
		file.WriteIt(NewHandPos);
		file.WriteIt(CameraPos);
		file.WriteIt(CameraFoc);
		file.WriteIt(ReportedHandPos);
		file.WriteIt(HandDelta);
		file.WriteIt(HandSpeed);
		file.WriteIt(HandDirection);
		file.WriteIt(HandCurvature);
		file.WriteIt(HandVelocity);
		file.WriteIt(HandSideSpeed);
		file.WriteIt(HandSequence);
		file.WritePtr(iface);
		file.WritePtr(LeashStatus);
		file.WriteIt(LastSpellGained);
		file.WriteIt(LastSpellGainedTurn);
		return true;
	}
	return false;
}

bool32_t GInterfaceStatus::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		uint32_t marker;
		file.ReadIt(marker);
		file.ReadIt(player_number);
		file.ReadIt(MultiPickupTicks);
		file.ReadIt(HandPhysics);
		magic_hand->Load(file);
		file.ReadIt(NumHands);
		file.ReadIt(field_0x94);
		file.ReadIt(UnlockValue);
		file.ReadIt(CameraTurns);
		file.ReadIt(NewHandPos);
		file.ReadIt(CameraPos);
		file.ReadIt(CameraFoc);
		file.ReadIt(ReportedHandPos);
		file.ReadIt(HandDelta);
		file.ReadIt(HandSpeed);
		file.ReadIt(HandDirection);
		file.ReadIt(HandCurvature);
		file.ReadIt(HandVelocity);
		file.ReadIt(HandSideSpeed);
		file.ReadIt(HandSequence);
		file.ReadPtr((GameThing**)&iface);
		file.ReadPtr((GameThing**)&LeashStatus);
		file.ReadIt(LastSpellGained);
		file.ReadIt(LastSpellGainedTurn);
		return true;
	}
	return false;
}

void GInterfaceStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

void GInterfaceStatus::ResolveLoad()
{
	guidance->Init(*this);
}

void GInterfaceStatus::Init(uint8_t player_number, GInterface* iface)
{
	SetToZero(iface);
	SetPlayerNumber(player_number);
	if (LeashStatus != NULL)
	{
		LeashStatus->player_number = player_number;
	}
	guidance->Init(*this);
	if (influence == NULL)
	{
		influence = NEW(869) GVirtualInfluence(this);
	}
}

void GInterfaceStatus::UnInit()
{
	guidance->Close();
	delete influence;
	influence = NULL;
}
