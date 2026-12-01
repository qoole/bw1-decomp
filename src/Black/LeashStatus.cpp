#include "LeashConstants.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "LeashStatus.h"

#include "ColourConstants.h" /* For White */
#include "GestureSectorConstants.h"

#include <Lionhead/LH3DLib/development/Leash.h>           /* For class Leash */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For class LH_SamplePlayOptions */

#include "Audio.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureMental.h"
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "GestureSystem.h"
#include "Global.h"
#include "Object.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h" /* For class GPlayer */
#include "ShowNeeds.h"
#include "ShowNeedsVisuals.h"
#include "TownCentre.h"
#include "TownDesireFlags.h"
#include "Utils.h"
#include "WorshipTotem.h"

void GLeashStatus::SetToZero()
{
	Activated = false;
	LeashWorks = true;
	LeashType = LEASH_TYPE_ROPE;
	AppliedForce = 0.0f;
	ObjectAttachedTo = NULL;
	ClearLeashLength();
	InterfaceStatus = NULL;
	GameTurnObjectAttached = 0;
}

void GLeashStatus::ClearLeashLength()
{
	LeashLength = 0.0f;
	HalfLeashLength = 0.0f;
}

void GLeashStatus::CalculateLeashLengthFromCreature(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		UpdateLeashLengthWhenAttachedToObject(creature, ObjectAttachedTo);
		return;
	}
	float height = creature->GetCreature3D()->GetStandingHeight();
	HalfLeashLength = LeashHalfLengthBase + LeashHalfLengthPerHeight * height;
	LeashLength = LeashLengthBase + LeashLengthPerHeight * height;
}

void GLeashStatus::UpdateLeashLengthWhenAttachedToObject(Creature* creature, GameThingWithPos* object)
{
	if (creature != NULL && object != NULL)
	{
		if (object->IsTree())
		{
			LeashLength = min(LEASH_TREE_MAX_LENGTH, creature->GetHeight() * LEASH_TREE_LENGTH_PER_HEIGHT);
			HalfLeashLength = LeashLength * LEASH_HALF_LENGTH_RATIO;
		}
		else
		{
			LeashLength = GUtils::GetDistanceInMetres(creature->Pos, object->Pos) * LEASH_OBJECT_LENGTH_SCALE;
			creature->GetCreature3D();
			if (LeashLength < LEASH_MIN_LENGTH)
			{
				LeashLength = LEASH_MIN_LENGTH;
			}
			else if (LeashLength > LEASH_MAX_LENGTH)
			{
				LeashLength = LEASH_MAX_LENGTH;
			}
			HalfLeashLength = LeashLength * LEASH_HALF_LENGTH_RATIO;
		}
	}
}

void GLeashStatus::SetType(LEASH_TYPE type, GPlayer* player)
{
	LeashType = type;
	DoConsequencesOfTypeChange(type, player);
}

void GLeashStatus::DoConsequencesOfTypeChange(LEASH_TYPE type, GPlayer* player)
{
	if (player != NULL)
	{
		if (player->GetCitadel() != NULL && player->GetCitadel()->GetCitadelHeart() != NULL)
		{
			player->GetCitadel()->GetCitadelHeart()->SetLeash(type);
		}
		if (player->GetCreature() != NULL)
		{
			player->GetCreature()->UpdateMoodsFromLeash(type);
		}
		if (player == GGame::g_game->MyPlayer())
		{
			GGame::g_game->gesture_system->Reset();
		}
	}
}

void GLeashStatus::Validate()
{
	if (ObjectAttachedTo != NULL && ObjectAttachedTo->IsAvailable() != true)
	{
		ObjectAttachedTo = NULL;
		GetInterfaceStatus()->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
}

void GLeashStatus::SetOnObject(Creature* creature, GameThingWithPos* object)
{
	if (object != NULL || ObjectAttachedTo != NULL)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.Follow = false;
		static bool32_t Alternate = true;
		Alternate = !Alternate;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + Alternate;
		if (creature->GetPlayer() == GGame::g_game->MyPlayer() &&
		    GetInterfaceStatus() == GGame::g_game->MyInterfaceStatus())
		{
			options.AttachedObject = NULL;
			options.Positional = false;
		}
		else
		{
			LHPoint pos;
			if (object != NULL)
			{
				pos = object->GetPos().GetLHPoint();
			}
			else
			{
				pos = GetObjectAttachedTo()->GetPos().GetLHPoint();
			}
			options.XPos = pos.x;
			options.YPos = pos.y;
			options.ZPos = pos.z;
			options.AttachedObject = creature->GetPlayer();
			options.Positional = true;
		}
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	ObjectAttachedTo = object;
	GameTurnObjectAttached = GGame::g_game->data.GameTurn;
	SetOn(creature, true);
	UpdateLeashLengthWhenAttachedToObject(creature, object);
	creature->LearnLessonFromLeashInstruction((Object*)object);
	TownDesireFlags* flags = dynamic_cast<TownDesireFlags*>(object);
	if (flags != NULL)
	{
		creature->mind->TownDesireToHelp = flags->DesireType;
		if (CreatureDesireActionEntry::GetCompassionForTownActionTable()[creature->mind->TownDesireToHelp].Actions[0] !=
		    CREATURE_ERROR)
		{
			creature->mind->CanChooseTownDesireToHelp = false;
		}
		else
		{
			creature->mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			creature->mind->CanChooseTownDesireToHelp = true;
		}
	}
	TownCentre* townCentre = dynamic_cast<TownCentre*>(object);
	if (townCentre != NULL && LeashType != LEASH_TYPE_EVIL)
	{
		creature->mind->desires.FindDominantDesire(INVALID_CREATURE_DESIRE);
		creature->mind->SetCheatDominantDesire(CREATURE_DESIRE_TO_IMPRESS, LEASH_CHEAT_DESIRE_SECONDS, false);
	}
	ShowNeedsVisuals* visuals = dynamic_cast<ShowNeedsVisuals*>(object);
	if (visuals != NULL && visuals->game_thing.Get() != NULL)
	{
		ShowNeeds* needs = dynamic_cast<ShowNeeds*>(visuals->game_thing.Get());
		if (needs != NULL && needs->thing.Get() != NULL)
		{
			WorshipTotem* totem = dynamic_cast<WorshipTotem*>(needs->thing.Get());
			if (totem != NULL && totem->Site.Get() != NULL)
			{
				creature->mind->agenda.ForcedActionFunction = &Creature::GiveFoodToWorshippers;
				creature->mind->agenda.ForcedActionBelief = creature->mind->AddBeliefAboutObject(creature, visuals);
			}
		}
	}
}

void GLeashStatus::SetOnHand(Creature* creature)
{
	ObjectAttachedTo = NULL;
	SetOn(creature, true);
	if (creature != NULL && creature->GetPlayer() == GGame::g_game->MyPlayer() &&
	    GetInterfaceStatus() == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		static bool32_t Alternate = true;
		Alternate = !Alternate;
		options.Follow = false;
		options.AttachedObject = NULL;
		options.Positional = false;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + Alternate;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

void GLeashStatus::SetOn(Creature* creature, bool32_t on)
{
	if (creature != NULL)
	{
		if (on && creature->LeashEnabled[LEASH_TYPE_ROPE])
		{
			Activated = true;
			LH3DCreature* creature3d = creature->GetCreature3D();
			LHPoint       startPoint;
			GetInterfaceStatus()->GetInterface()->GetLeashStartPoint(&startPoint, true);
			LHMatrix* matrices = creature3d->SafeBuffer0;
			long      headBone = creature3d->GetHeadGrowBone();
			GetInterfaceStatus()->GetInterface()->PlayerLeash->Init(&matrices[headBone].GetPos(), &startPoint);
			DoConsequencesOfTypeChange(LeashType, creature->GetPlayer());
			CalculateLeashLengthFromCreature(creature);
			if (this == GGame::g_game->MyInterfaceStatus()->LeashStatus)
			{
				if (ObjectAttachedTo == NULL)
				{
					GetInterfaceStatus()->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL,
					                                                     IMM_EFFECT_DONT_CHANGE);
				}
				else
				{
					GetInterfaceStatus()->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
				}
			}
			return;
		}
		Activated = false;
		ObjectAttachedTo = NULL;
		if (LeashType != LEASH_TYPE_ROPE)
		{
			if (creature->mind->desires.CheatDominantDesire != INVALID_CREATURE_DESIRE)
			{
				creature->mind->desires.UnsuppressAllDesires();
			}
			creature->mind->desires.CheatDominantDesire = INVALID_CREATURE_DESIRE;
		}
		creature->GetCreature3D()->LeashForce = 0.0f;
		creature->LeashControl = LEASH_CONTROL_NONE;
		creature->ConfinementRadius = 0.0f;
		for (uint32_t action = 0; action < NUM_CREATURE_ACTIONS; action++)
		{
			creature->mind->agenda.ActionUnavailableWhenConfined[action] = false;
		}
		GetInterfaceStatus()->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
		if (GetPlayer() == GGame::g_game->MyPlayer())
		{
			GGame::g_game->gesture_system->Reset();
		}
	}
}

void GLeashStatus::Toggle(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		if (dynamic_cast<TownDesireFlags*>(ObjectAttachedTo) != NULL)
		{
			creature->mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			creature->mind->CanChooseTownDesireToHelp = true;
		}
		ObjectAttachedTo = NULL;
		GetInterfaceStatus()->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
		return;
	}
	SetOn(creature, !Activated);
}

void GLeashStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GLeashStatus::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Activated);
		file.WriteIt(LeashWorks);
		file.WriteIt(LeashType);
		file.WriteIt(player_number);
		file.WriteIt(AppliedForce);
		file.WritePtr(ObjectAttachedTo);
		file.WriteIt(HalfLeashLength);
		file.WriteIt(LeashLength);
		file.WritePtr(InterfaceStatus);
		file.WriteIt(GameTurnObjectAttached);
		return true;
	}
	return false;
}

bool32_t GLeashStatus::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Activated);
		file.ReadIt(LeashWorks);
		file.ReadIt(LeashType);
		file.ReadIt(player_number);
		file.ReadIt(AppliedForce);
		file.ReadPtr((GameThing**)&ObjectAttachedTo);
		file.ReadIt(HalfLeashLength);
		file.ReadIt(LeashLength);
		file.ReadPtr((GameThing**)&InterfaceStatus);
		file.ReadIt(GameTurnObjectAttached);
		return true;
	}
	return false;
}

GPlayer* GLeashStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}

void GLeashStatus::ResolveLoad() {}

void GLeashStatus::ResolveLoadForCreature()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && player->GetCreature() != NULL)
	{
		SetOn(player->GetCreature(), Activated);
	}
}
