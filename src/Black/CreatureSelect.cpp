#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureSelect.h"

#include "ColourConstants.h" /* For White */

#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMenu.h>   /* For BMan_Btn */
#include <Lionhead/LH3DLib/development/LH3DVideo.h>  /* For LH3DVideo::Col */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h> /* For class LHSession */
#include <re_common.h>                               /* For CLAMP */

#include "ControlHand.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureActionInfo.h"
#include "CreatureFileName.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreatureMentalLearnAction.h"
#include "CreaturePhysical.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "Packet.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysHandFX.h"
#include "PSysProcessInfo.h"
#include "SoundTag.h"
#include "Spell.h"
#include "Town.h"
#include "Utils.h"

#define SPELL_MAX_ENERGY_DIFF              0.7f
#define SPELL_CAST_FROM_ABOVE_HEIGHT       10.0f
#define SPELL_CAST_FROM_ABOVE_TARGET_SCALE 1.3f

const float SpellHandParticlesMinScale = 0.4f;
const float SpellHandParticlesMaxScale = 1.0f;

CreatureSelect* CreatureSelect::Create(Prss* parent)
{
	CreatureSelect* select = NEW(46) CreatureSelect;
	select->Parent = parent;
	select->Sub = NULL;
	select->Active = true;
	setfocus(select);
	GGame::g_game->MyInterface()->GetRenderHand()->SetEditorControl(true);
	return select;
}

Prss* CreatureSelect::ProcessTurn()
{
	if (!Active)
	{
		GGame::g_game->MyInterface()->GetRenderHand()->Show(true);
		delete this;
		return NULL;
	}
	return this;
}

void CreatureSelect::Display()
{
	if (Active)
	{
		int      x = (LHSys::TheSystem.screen.width - CREATURE_SELECT_MENU_WIDTH) / 2;
		int      y = (LHSys::TheSystem.screen.height - CREATURE_SELECT_MENU_HEIGHT) / 2;
		bool32_t singlePlayer =
			GGame::g_game->network.session->Players.count == CREATURE_SELECT_OTHER_CREATURE_PLAYER_COUNT;
		if (MainMenu)
		{
			if (GGame::g_game->MyPlayer()->creature.Get() != NULL)
			{
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Remove creature",
				         CREATURE_SELECT_BUTTON_REMOVE);
			}
			else
			{
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lgreen, "Load OLD creature",
				         CREATURE_SELECT_BUTTON_LOAD);
				y += CREATURE_SELECT_ROW_HEIGHT;
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Create NEW creature",
				         CREATURE_SELECT_BUTTON_CREATE);
			}
			y += CREATURE_SELECT_ROW_HEIGHT;
			if (singlePlayer)
			{
				if (GGame::g_game->OtherPlayer()->creature.Get() != NULL)
				{
					BMan_SetX(x);
					BMan_SetY(y);
					BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Remove other creature",
					         CREATURE_SELECT_BUTTON_REMOVE_OTHER);
					y += CREATURE_SELECT_ROW_HEIGHT;
				}
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 1, false, &lblue, "Create OTHER creature",
				         CREATURE_SELECT_BUTTON_CREATE);
				y += CREATURE_SELECT_ROW_HEIGHT;
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lred, "cancel", CREATURE_SELECT_BUTTON_CANCEL);
			}
		}
		else
		{
			char* text;
			BMan_SetX(x);
			BMan_SetY(y);
			y += CREATURE_SELECT_ROW_HEIGHT;
			switch (Type)
			{
			case CREATURE_SELECT_TYPE_NEW:
				text = "New creature";
				break;
			case CREATURE_SELECT_TYPE_OTHER:
				text = "Other creature";
				break;
			case CREATURE_SELECT_TYPE_CONVERT:
				text = "Convert creature";
				break;
			}
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, text, CREATURE_SELECT_BUTTON_NONE);
			for (int i = 0; i < CREATURE_TYPE_LAST; i++)
			{
				BMan_SetX(x);
				BMan_SetY(y);
				y += CREATURE_SELECT_ROW_HEIGHT;
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, i, false, &lgreen, (char*)CreatureFileName::Table[i].Name,
				         CREATURE_SELECT_BUTTON_CHOOSE);
			}
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lred, "cancel", CREATURE_SELECT_BUTTON_CANCEL);
		}
	}
}

void CreatureSelect::ClickFunction(int id, int button, int data)
{
	switch (id)
	{
	case CREATURE_SELECT_BUTTON_CREATE:
		MainMenu = false;
		Type = (CREATURE_SELECT_TYPE)data;
		return;
	case CREATURE_SELECT_BUTTON_LOAD: {
		short z = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellZ);
		short x = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellX);
		GGame::g_game->SetPacket(PACKET_TYPE_LOAD_MY_CREATURE, x, z, -1);
		break;
	}
	case CREATURE_SELECT_BUTTON_CHOOSE:
		ChooseCreature(data);
		return;
	case CREATURE_SELECT_BUTTON_REMOVE: {
		short z = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellZ);
		short x = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellX);
		GGame::g_game->SetPacket(PACKET_TYPE_SET_CREATURE, x, z, -1);
		break;
	}
	case CREATURE_SELECT_BUTTON_REMOVE_OTHER: {
		short z = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellZ);
		short x = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellX);
		GGame::g_game->SetPacket(PACKET_TYPE_SET_OTHER_CREATURE, x, z, -1);
		break;
	}
	case CREATURE_SELECT_BUTTON_CANCEL:
		break;
	default:
		return;
	}
	Terminate();
}

void CreatureSelect::ChooseCreature(int creature_type)
{
	switch (Type)
	{
	case CREATURE_SELECT_TYPE_NEW: {
		short z = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellZ);
		short x = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellX);
		GGame::g_game->SetPacket(PACKET_TYPE_SET_CREATURE, x, z, creature_type);
		Terminate();
		break;
	}
	case CREATURE_SELECT_TYPE_OTHER: {
		short z = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellZ);
		short x = static_cast<short>(GGame::g_game->MyInterfaceStatus()->Pos.CellX);
		GGame::g_game->SetPacket(PACKET_TYPE_SET_OTHER_CREATURE, x, z, creature_type);
		Terminate();
		break;
	}
	case CREATURE_SELECT_TYPE_CONVERT:
		Terminate();
		break;
	}
}

void Creature::ShowLessonGeneral(CreatureBelief* belief, long argument)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_SHOW_LEARNT_LESSON,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::ShowLessonPickUp(CreatureBelief* belief, long argument) {}

void Creature::ShowLessonThrow(CreatureBelief* belief, long argument)
{
	CreatureBelief* object = GetNearbyObject(&GameThingWithPos::CanBePickedUpByCreature, NULL, NULL);
	if (object != NULL)
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, mind->GetBeliefAboutObject(this),
		                            CREATURE_PRACTICE_THROW, object, NULL, false, true);
	}
}

void Creature::MakeCreatureUseObject(CreatureBelief* belief, long argument)
{
	ForceMeToActOnObject(dynamic_cast<Object*>(belief->Pointer));
}

void Creature::ShowLessonStomp(CreatureBelief* belief, long argument)
{
	CreatureBelief* object = GetNearbyObject(&GameThingWithPos::CanBeStompedOnByCreature, NULL, NULL);
	if (object != NULL && mind->desires.IsActivated(CREATURE_DESIRE_ANGER))
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_ANGER, NULL, CREATURE_STOMP, object, NULL, false, true);
	}
}

void Creature::ShowLessonDance(CreatureBelief* belief, long argument)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_PRACTICE_DANCE,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::MakeCreatureFollowHand(CreatureBelief* belief, long argument)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_IDLE_AROUND_WITH_PLAYER, NULL, CREATURE_GO_TO_HAND,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::ShowLessonRun(CreatureBelief* belief, long argument)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_RUN_TO_OBJECT, belief, NULL, false, true);
}

float Creature::SigmoidThreshold(float threshold, float value)
{
	if (value <= 0.0f)
	{
		return 0.0f;
	}
	return GUtils::SigmoidThreshold(threshold, value);
}

void Creature::DoPostSpellCastThings(Spell* spell, int flags)
{
	if (!flags && CurrentSpell != NULL)
	{
		MaintainSpell(reinterpret_cast<uint32_t>(spell), GMagicEffectInfo::Infos[spell->magic_type].CostToCreate);
	}
}

void Creature::DestroySpell()
{
	if (CurrentSpell != NULL)
	{
		if (CurrentSpell->MaxDuration < 0.0f)
		{
			CurrentSpell->CloseDown();
		}
		CurrentSpell = NULL;
	}
	if (LeftHandSpellParticles != NULL)
	{
		LeftHandSpellParticles->CloseDown();
	}
	if (RightHandSpellParticles != NULL)
	{
		RightHandSpellParticles->CloseDown();
	}
	if (SpotVisual != NULL)
	{
		SpotVisual->ToBeDeleted(false);
		SpotVisual = NULL;
	}
}

float Creature::ConvertSpellChantsToEnergyDiff(float chants)
{
	return chants / ((physical->GetUserSize() * GetInfo()->SpellSizeScale + physical->GetStrength() + 1.0f) *
	                 GetInfo()->SpellChantParams[0]);
}

float Creature::GetMaxSpellChantsAvailable()
{
	const CreatureInfo* info = GetInfo();
	return (physical->GetUserSize() + physical->GetStrength() + 1.0f) *
	       (physical->GetEnergy() - info->SpellChantParams[1]) * info->SpellChantParams[0];
}

bool32_t Creature::HasEnoughEnergyToCastSpell(MAGIC_TYPE magic_type)
{
	float energy = ConvertSpellChantsToEnergyDiff(GMagicEffectInfo::Infos[magic_type].CostToCreate);
	GetCreature3D();
	return physical->GetExhaustion() < CREATURE_MAX_EXHAUSTION_TO_CAST_SPELL - energy;
}

float Creature::MaintainSpell(uint32_t spell, float amount)
{
	if (amount <= 0.0f)
	{
		return amount;
	}
	float maxChants = GetMaxSpellChantsAvailable();
	if (maxChants <= 0.0f)
	{
		return 0.0f;
	}
	if (maxChants > amount)
	{
		float energyDiff = ConvertSpellChantsToEnergyDiff(amount);
		CLAMP(energyDiff, 0.0f, SPELL_MAX_ENERGY_DIFF);
		CreaturePhysical* body = physical;
		body->Energy +=
			-(energyDiff *
		      CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[reinterpret_cast<Spell*>(spell)->magic_type]
		          .EnergyCostScale);
		CLAMP(body->Energy, 0.0f, body->GetMaxEnergy());
		physical->Exhaustion = physical->GetExhaustion() + energyDiff;
		return amount;
	}
	float energyDiff = ConvertSpellChantsToEnergyDiff(maxChants);
	CLAMP(energyDiff, 0.0f, SPELL_MAX_ENERGY_DIFF);
	CreaturePhysical* body = physical;
	body->Energy +=
		-(energyDiff *
	      CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[reinterpret_cast<Spell*>(spell)->magic_type]
	          .EnergyCostScale);
	CLAMP(body->Energy, 0.0f, body->GetMaxEnergy());
	physical->Exhaustion = physical->GetExhaustion() + energyDiff;
	return maxChants;
}

void Creature::InitialUpdateSpellInfo(GameThingWithPos* target, const MapCoords& pos, MAGIC_TYPE type,
                                      PSysProcessInfo* info)
{
	GMagicInfo* magicInfo = GMagicInfo::Infos[type];
	info->InterfacePosition.y = LH3DIsland::GetAltitude(pos) + pos.Altitude();
	info->InterfacePosition.x = pos.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	info->InterfacePosition.z = pos.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	if (magicInfo->IsCreatureCastsFromAbove())
	{
		info->GesturePosition = info->InterfacePosition;
		float height = SPELL_CAST_FROM_ABOVE_HEIGHT;
		if (target != NULL)
		{
			if (target->GetHeight() * SPELL_CAST_FROM_ABOVE_TARGET_SCALE >= SPELL_CAST_FROM_ABOVE_HEIGHT)
			{
				height = target->GetHeight() * SPELL_CAST_FROM_ABOVE_TARGET_SCALE;
			}
		}
		info->GesturePosition.y += height;
		if (LeftHandSpellParticles != NULL)
		{
			LeftHandSpellParticles->CloseDown();
		}
		if (RightHandSpellParticles != NULL)
		{
			RightHandSpellParticles->CloseDown();
		}
		LH3DCreature* creature3d = GetCreature3D();
		LHPoint       rightHandPos = *creature3d->GetBonePos(creature3d->RightHand);
		LHPoint       leftHandPos = *creature3d->GetBonePos(creature3d->GetMirrorBone(creature3d->RightHand));
		float         scale =
			GetScale() * (SpellHandParticlesMaxScale - SpellHandParticlesMinScale) * 0.5f + SpellHandParticlesMinScale;
		LeftHandSpellParticles =
			GParticleContainer::CreateSpotVisual(MapCoords(leftHandPos), SPOT_VISUAL_MAGIC_BEAM, scale, this);
		if (LeftHandSpellParticles != NULL)
		{
			LeftHandSpellParticles->AddTarget(info->GesturePosition);
		}
		RightHandSpellParticles =
			GParticleContainer::CreateSpotVisual(MapCoords(rightHandPos), SPOT_VISUAL_MAGIC_BEAM, scale, this);
		if (RightHandSpellParticles != NULL)
		{
			RightHandSpellParticles->AddTarget(info->GesturePosition);
		}
	}
}

void Creature::UpdateSpellInfo(Spell* spell, PSysProcessInfo* info)
{
	GMagicInfo* magicInfo = NULL;
	if (spell != NULL)
	{
		magicInfo = spell->GetMagicInfo();
	}
	if (magicInfo == NULL || !magicInfo->IsCreatureCastsFromAbove())
	{
		LHPoint handPos;
		physical->Creature3d->FillAverageHandPos(handPos);
		info->GesturePosition = handPos;
	}
	info->CameraForwardUnitVector = info->InterfacePosition - info->GesturePosition;
	info->CameraForwardUnitVector.Normalise();
}

void Creature::ForceActionCastSpellOnObject(MAGIC_TYPE magic_type, Object* object)
{
	mind->agenda.ForcedActionFunction = &Creature::CopyPlayerSpell;
	mind->agenda.ForcedActionBelief = mind->AddBeliefAboutObject(this, object);
	mind->agenda.ForcedActionArgument = magic_type;
}

void Creature::CopyPlayerSpell(CreatureBelief* belief, long magic_type)
{
	CREATURE_ACTION  action = GetCreatureActionFromMagicType((MAGIC_TYPE)magic_type);
	CREATURE_DESIRES desire = CreatureActionInfo::g_CreatureActionInfos[action].PlanIndex;
	CreatureBelief*  activity = AddBeliefAboutAssociatedObject(belief);
	if (activity == NULL)
	{
		activity = mind->GetBeliefAboutObject(this);
	}
	LH3DCreature* creature3d = GetCreature3D();
	creature3d->EndAnyAnimsRapidly();
	creature3d->StopMoving();
	FinishActionUnsuccessfully("Copying player spell", true, true);
	ForceActivityAndForceAction(desire, activity, action, belief, NULL, false, true);
}

SPELL_SEED_TYPE Creature::ChooseSpellSeedTypeToSteal(GameThingWithPos* object)
{
	Town* victimTown = object->GetTown();
	if (victimTown != NULL && GetPlayer() != NULL)
	{
		for (uint32_t type = 0; type < SPELL_SEED_TYPE_LAST; type++)
		{
			if (victimTown->GetSpellIcon((SPELL_SEED_TYPE)type) != NULL)
			{
				bool32_t hasSpell = false;
				for (Town* town = GetPlayer()->towns.GetNext(NULL); town != NULL; town = town->next)
				{
					if (town->GetSpellIcon((SPELL_SEED_TYPE)type) != NULL)
					{
						hasSpell = true;
					}
				}
				if (!hasSpell)
				{
					return (SPELL_SEED_TYPE)type;
				}
			}
		}
	}
	return SPELL_SEED_TYPE_NONE;
}

Town* Creature::FindTownBelongingToMeWhichNeedsSpell(SPELL_SEED_TYPE type)
{
	GPlayer* player = GetPlayer();
	if (player != NULL)
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			if (town->GetSpellIcon(type) == NULL)
			{
				return town;
			}
		}
	}
	return NULL;
}

bool32_t Creature::CanBeSuckedIntoVortex(LandscapeVortex* vortex)
{
	return (CanGoThroughVortex && GetInterfaceStatusLeashOn() != NULL) ||
	       (Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT);
}

void Creature::SetCreedPower(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	LH3DCreature* creature3d = GetCreature3D();
	if (creature3d != NULL)
	{
		if (creature3d->Glows == NULL)
		{
			creature3d->Glows = HandGlows::Create();
		}
		bool wasActive = creature3d->Glows->IsAnyActive();
		creature3d->Glows->SetScalePowerTime(type, scale, power, time);
		bool isActive = creature3d->Glows->IsAnyActive();
		if (wasActive != isActive)
		{
			if (isActive)
			{
				SoundTag::Create(this, LH_SAMPLE_G_CREED_01, true, 2, -1, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			}
			else
			{
				SoundTag::Remove(this, LH_SAMPLE_G_CREED_01, AUDIO_SFX_BANK_TYPE_IN_GAME);
			}
		}
	}
}

void Creature::GetCreedPower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	LH3DCreature* creature3d = GetCreature3D();
	if (creature3d != NULL && creature3d->Glows != NULL)
	{
		creature3d->Glows->GetScalePower(type, scale, power);
	}
	else
	{
		*power = 0.0f;
		*scale = 0.0f;
	}
}

void Creature::GetPSysBeamTargetPos(LHPoint* pos)
{
	LH3DCreature* creature3d = GetCreature3D();
	if (creature3d != NULL)
	{
		LHPoint head = *creature3d->GetHeadPos();
		*pos = head;
	}
}

void Creature::ProcessSpells()
{
	LH3DCreature* creature3d = GetCreature3D();
	if (CurrentSpell != NULL && !CurrentSpell->IsAvailable())
	{
		CurrentSpell = NULL;
	}
	if (LeftHandSpellParticles != NULL)
	{
		if (!LeftHandSpellParticles->IsAvailable())
		{
			LeftHandSpellParticles = NULL;
		}
		else
		{
			LHPoint handPos = *creature3d->GetBonePos(creature3d->GetMirrorBone(creature3d->GetRightHand()));
			LeftHandSpellParticles->SetPos(MapCoords(handPos));
		}
	}
	if (RightHandSpellParticles != NULL)
	{
		if (!RightHandSpellParticles->IsAvailable())
		{
			RightHandSpellParticles = NULL;
		}
		else
		{
			LHPoint handPos = *creature3d->GetBonePos(creature3d->GetRightHand());
			RightHandSpellParticles->SetPos(MapCoords(handPos));
		}
	}
	if (SwapMindEffect != NULL && !SwapMindEffect->IsAvailable())
	{
		SwapMindEffect = NULL;
	}
}

float Creature::NumTimesMagicActionMustBeSeenBeforeItIsLearnt(unsigned long magic_type)
{
	if (magic_type < MAGIC_TYPE_LAST)
	{
		return CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[magic_type].TimesMustBeSeen *
		       GetInfo()->MagicActionSeenScale;
	}
	return 0.0f;
}
