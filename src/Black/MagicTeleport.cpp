#include "MagicTeleport.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Reaction.h"
#include "SpellTeleport.h"
#include "Player.h"

#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include "GameReturns.h"
#include "HalfLifeConstants.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MagicTeleportInfo.h"
#include "MobileStaticInfo.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "ParticleContainer.h"
#include "SpellEventInfo.h"
#include "SpellSeed.h"
#include "Utils.h"
#include "Villager.h"

// BW1W120 005fbe90
static bool32_t IsMultiMapFixed(Object* object);

Spell* GMagicTeleportInfo::AllocSpell(GameThing* caster) const
{
	return NEW(27) SpellTeleport(GetMagicType(), caster);
}

bool32_t GMagicTeleportInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	if (coords.FindObject(IsMultiMapFixed, MagicTeleport::GetRadius(), NULL) != NULL)
	{
		return false;
	}
	return GMagicInfo::CanCast(coords, caster);
}

static bool32_t IsMultiMapFixed(Object* object)
{
	return object->AsMultiMapFixed() != NULL;
}

int SpellTeleport::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                               const PSysProcessInfo& info)
{
	MagicTeleport* teleport = MagicTeleport::Create(pos, this);
	Objects.Add(teleport);
	return Spell::InitWithPos(creator, pos, cast_data, info);
}

float SpellTeleport::PayForTeleport(float cost)
{
	return PayFor(cost, true);
}

GMagicTeleportInfo* SpellTeleport::GetMagicInfo() const
{
	GMagicInfo* info = GMagicInfo::Infos[magic_type];
	if (dynamic_cast<GMagicTeleportInfo*>(info) != NULL)
	{
		return (GMagicTeleportInfo*)info;
	}
	return NULL;
}

bool32_t MagicTeleport::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadPtr((GameThing**)&TeleportReaction);
		file.ReadPtr((GameThing**)&Spell);
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WritePtr(TeleportReaction);
		file.WritePtr(Spell);
		file.WritePtr(Player);
		return true;
	}
	return false;
}

MagicTeleport::MagicTeleport() : next(NULL), TeleportReaction(NULL), Spell(NULL), Player(NULL)
{
	ClearPSys();
}

bool32_t MagicTeleport::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeSetOnFire(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeThrownByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStonedAndEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeFoughtByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanActAsAContainer(Creature* creature)
{
	return false;
}

uint32_t MagicTeleport::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TELEPORT;
}

char* MagicTeleport::GetDebugText()
{
	return "MagicTeleport:";
}

MagicTeleport::MagicTeleport(const MapCoords& coords, SpellTeleport* spell)
	: MobileStatic(coords, GetMobileStaticInfo(), NULL, 0.0f, 1.0f), next(NULL), TeleportReaction(NULL), Spell(NULL),
	  Player(NULL)
{
	ClearPSys();
	Spell = spell;
	Player = Spell->GetPlayer();
	if (Player != NULL)
	{
		Player->teleports.AddToFirst(this);
		TeleportReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_TELEPORT, GetPlayer(), false);
	}
}

void MagicTeleport::ClearPSys()
{
	PSys = NULL;
}

MagicTeleport* MagicTeleport::Create(const MapCoords& coords, SpellTeleport* spell)
{
	MagicTeleport* teleport = NEW(164) MagicTeleport(coords, spell);
	if (teleport != NULL)
	{
		teleport->CallVirtualFunctionsForCreation(coords);
		teleport->SetScale(teleport->GetScale() * 0.01f);
	}
	return teleport;
}

void MagicTeleport::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileStatic::CallVirtualFunctionsForCreation(coords);
	LHPoint position;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, position);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		LHPoint velocity(0.0f, 0.0f, 0.0f);
		PSys = PSysInterface::Create(NULL, PARTICLE_TYPE_TELEPORT_VORTEX, position, velocity, 1.0f,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->SetPlayer(GetPlayer());
		}
	}
}

MagicTeleport::~MagicTeleport() {}

void MagicTeleport::ToBeDeleted(bool32_t delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		GPlayer* player = GetPlayer();
		if (player == NULL)
		{
			return;
		}
		player->teleports.Remove(this);
		LivingMapCoordsPairs.RemoveAll();
	}
	MobileStatic::ToBeDeleted(delete_now);
}

GMobileStaticInfo* MagicTeleport::GetMobileStaticInfo()
{
	return &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_TELEPORT];
}

GPlayer* MagicTeleport::GetPlayer()
{
	return Player;
}

bool32_t MagicTeleport::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink != NULL)
	{
		return Spell->SpellSeedLink->ValidForPlaceInHand(status);
	}
	return false;
}

bool32_t MagicTeleport::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink != NULL)
	{
		status->PlaceObjectInMagicHand(Spell->SpellSeedLink);
	}
	return false;
}

bool32_t MagicTeleport::IsSolidToNewAbode()
{
	return true;
}

bool32_t MagicTeleport::ValidToApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() != GetPlayer())
	{
		return false;
	}
	return GetPlayer()->teleports.count != 1;
}

bool32_t MagicTeleport::ApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	villager->SetTopState(VILLAGER_STATE_FLYING);
	status->GetInterface()->RemoveCurrentHandObjectAndPlaceOnMap(Pos, villager);
	villager->SetTopState(VILLAGER_STATE_LANDED);
	villager->DecideWhatToDo();
	MapCoords destPos;
	villager->GetFinalDestPos(&destPos);
	AddLivingMapCoordsPair(villager, destPos);
	if (DoTeleport(villager, true) == true)
	{
		villager->DecideWhatToDo();
		return true;
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

bool MagicTeleport::ShouldLivingThingReact(Living* living)
{
	bool     result = false;
	GPlayer* player = GetPlayer();
	if (player == NULL)
	{
		return false;
	}
	if (!living->IsMoving())
	{
		return false;
	}
	MapCoords destPos;
	living->GetFinalDestPos(&destPos);
	for (MagicTeleport* teleport = player->teleports.head; teleport != NULL; teleport = teleport->next)
	{
		if (teleport != this)
		{
			float    direct = (float)GUtils::FastDistance(living->Pos, destPos);
			uint32_t viaTeleport =
				GUtils::FastDistance(living->Pos, Pos) + GUtils::FastDistance(teleport->Pos, destPos);
			if ((float)viaTeleport * 1.2f < direct)
			{
				result = true;
				break;
			}
		}
	}
	return result;
}

void MagicTeleport::AddLivingMapCoordsPair(Living* living, const MapCoords& pos)
{
	LivingDestPosPair pair(living, pos);
	if (LivingMapCoordsPairs.Find(pair) != NULL)
	{
		LivingMapCoordsPairs.Remove(pair);
	}
	LivingMapCoordsPairs.Add(pair);
}

bool32_t MagicTeleport::DoTeleport(Living* living, bool force)
{
	GPlayer* player = GetPlayer();
	if (player != NULL)
	{
		LHLinkedNode<LivingDestPosPair>* node;
		{
			LivingDestPosPair pair(living);
			node = LivingMapCoordsPairs.Find(pair);
		}
		if (node != NULL)
		{
			MapCoords* destPos = &node->payload.Pos;
			float      bestScore = 0.0f;
			if (force)
			{
				bestScore = -1000000.0f;
			}
			MagicTeleport* bestTeleport = NULL;
			for (MagicTeleport* teleport = player->teleports.head; teleport != NULL; teleport = teleport->next)
			{
				if (teleport != this)
				{
					float score = GUtils::GetDistanceInMetres(destPos, &living->Pos) -
					              GUtils::GetDistanceInMetres(destPos, &teleport->Pos);
					if (score > bestScore)
					{
						bestScore = score;
						bestTeleport = teleport;
					}
				}
			}
			if (bestTeleport != NULL)
			{
				if (Spell != NULL)
				{
					LHPoint position;
					GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(Pos, position);
					SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, position);
					Spell->SpellEvent(info);
					float distance = -bestScore;
					float cost = distance * Spell->GetMagicInfo()->DistanceCostMultiplier * 0.001f;
					Spell->PayForTeleport(cost);
				}
				GParticleContainer::CreateSpotVisual(living->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
				GParticleContainer::CreateSpotVisual(bestTeleport->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
				MapCoords newPos = bestTeleport->Pos;
				living->MoveByTeleport(newPos);
				return true;
			}
		}
	}
	return false;
}

bool32_t MagicTeleport::ProcessTeleport()
{
	LHLinkedNode<LivingDestPosPair>* node = LivingMapCoordsPairs.head.Get();
	while (node != NULL)
	{
		LHLinkedNode<LivingDestPosPair>* nextNode = node->next.Get();
		if (node->payload.LivingThing == NULL || node->payload.LivingThing->IsAvailable() != true ||
		    node->payload.LivingThing->GetReaction() != TeleportReaction)
		{
			LivingDestPosPair pair = node->payload;
			LivingMapCoordsPairs.Remove(pair);
		}
		node = nextNode;
	}
	return true;
}

void GPlayer::ProcessTeleports()
{
	FOREACH_LH_LIST_HEAD_SAFE(MagicTeleport, teleport, teleports)
	{
		if (teleport->IsAvailable() == true)
		{
			teleport->ProcessTeleport();
		}
	}
}

float MagicTeleport::GetRadius()
{
	return MAGIC_TELEPORT_RADIUS;
}

float MagicTeleport::Get2DRadius()
{
	return GetRadius();
}

void MagicTeleport::Draw()
{
	LHPoint position;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, position);
	if (Spell != NULL && Spell->SpellSeedLink != NULL)
	{
		GInterface::SendInvisibleDrawCollision(this, &position, 3.0f);
	}
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		PSys->Process(info, LH3DTech::g_game_time_inc);
		PSys->Draw(1.0f, true);
	}
}

bool MagicTeleport::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t MagicTeleport::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t MagicTeleport::IsEffectReceiver(EffectValues* values)
{
	return false;
}
