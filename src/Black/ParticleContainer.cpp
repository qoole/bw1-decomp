#include "ParticleContainer.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>        /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"  /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "MapCoords.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "Reaction.h"
#include "SpotVisualInfo.h"

GSpotVisualInfo GSpotVisualInfo::Infos[SPOT_VISUAL_TYPE_LAST];

void GParticleContainer::ProcessParticleContainers()
{
	FOREACH_LH_LIST_HEAD_SAFE(GParticleContainer, container, GGame::g_game->GameLists.ParticleContainers)
	{
		if (container->IsAvailable() == true && container->Process() == 5)
		{
			container->ToBeDeleted(false);
		}
	}
}

void GParticleContainer::DrawParticleContainers()
{
	FOREACH_LH_LIST_HEAD(GParticleContainer, container, GGame::g_game->GameLists.ParticleContainers)
	{
		container->Draw();
	}
}

GParticleContainer::GParticleContainer(const MapCoords& coords, GameThingWithPos* thing, const GSpotVisualInfo* info,
                                       float scale)
	: GameThingWithPos(coords)
{
	SetToZero();
	this->thing = thing;
	GGame::g_game->GameLists.ParticleContainers.AddToFirst(this);
	if (info->ReactionType != NUM_REACTION_FUNCTIONS)
	{
		Reaction::CreateReaction(this, info->ReactionType, thing != NULL ? thing->GetPlayer() : NULL, false);
	}
	field_0x38 = info->field_0x4c == 1;
}

void GParticleContainer::SetToZero()
{
	ParticleSystem = NULL;
	field_0x38 = false;
	ParticleStrength = 1.0f;
	thing = NULL;
}

void GParticleContainer::ToBeDeleted(int param_1)
{
	GGame::g_game->GameLists.ParticleContainers.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	GameThingWithPos::ToBeDeleted(param_1);
}

void GParticleContainer::Draw()
{
	if (ParticleSystem != NULL)
	{
		if (field_0x38)
		{
			ParticleSystem->AddDrawing(GGame::g_game->TurnFraction, *ParticleSystem->GetOrigin());
		}
		else
		{
			ParticleSystem->Draw(true);
		}
	}
}

uint32_t GParticleContainer::Process()
{
	if (thing.Get() != NULL && !thing->IsAvailable())
	{
		thing = NULL;
		CloseDownParticleSystem();
	}
	if (Duration >= 0)
	{
		Duration--;
		if (Duration <= 0)
		{
			CloseDownParticleSystem();
		}
	}
	if (ParticleSystem != NULL)
	{
		PSysProcessInfo info;
		info.Strength = ParticleStrength;
		ParticleSystem->SetOrigin(Pos.GetLHPoint());
		return ParticleSystem->Process(info);
	}
	return 5;
}

void GParticleContainer::CloseDown()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

void GParticleContainer::AddTarget(const LHPoint& target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

void GParticleContainer::AddTarget(GameThing* target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

void GParticleContainer::SetPlayer(GPlayer* param_1)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetPlayer(param_1);
	}
}

void GParticleContainer::SetParticleStrength(float strength)
{
	ParticleStrength = strength;
}

void GParticleContainer::SetScale(float param_1)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(param_1);
	}
}

bool32_t GParticleContainer::Init(const MapCoords& coords, PARTICLE_TYPE type, float scale, long duration)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	Pos = coords;
	Duration = duration;
	ParticleSystem =
		PSysInterface::Create(NULL, type, pos, LHPoint(0.0f, 0.0f, 0.0f), scale, PSysInterface::NET_GAME_TYPE_GAME);
	return ParticleSystem != NULL;
}

GParticleContainer* GParticleContainer::Create(const MapCoords& coords, GameThingWithPos* thing,
                                               const GSpotVisualInfo* info, float scale, long duration)
{
	GParticleContainer* container = NULL;
	PARTICLE_TYPE       type = info->ParticleType;
	if (type != PARTICLE_TYPE_NONE)
	{
		container = NEW(225) GParticleContainer(coords, thing, info, scale);
		if (container != NULL)
		{
			if (container->Init(coords, type, scale, duration) != true)
			{
				container->ToBeDeleted(false);
				container = NULL;
			}
			else if (thing != NULL && info->field_0x50)
			{
				container->AddTarget(thing);
			}
		}
	}
	return container;
}

GParticleContainer* GParticleContainer::CreateSpotVisual(const MapCoords& pos, SPOT_VISUAL_TYPE type, float scale,
                                                         GameThingWithPos* thing)
{
	const GSpotVisualInfo* info = &GSpotVisualInfo::Infos[type];
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	return Create(pos, thing, info, scale, info->Duration);
}

GParticleContainer* GParticleContainer::CreateSpotVisualWithSpecifiedDuration(const MapCoords& pos,
                                                                              SPOT_VISUAL_TYPE type, float scale,
                                                                              long duration, GameThingWithPos* thing)
{
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	return Create(pos, thing, &GSpotVisualInfo::Infos[type], scale, duration);
}

void GParticleContainer::CloseDownParticleSystem()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

bool32_t GParticleContainer::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(field_0x38);
		file.WritePtr(thing.Get());
		file.WriteSafe(reinterpret_cast<PSysBase* const&>(ParticleSystem));
		file.WriteSafe(Duration);
		file.WriteIt(ParticleStrength);
		return true;
	}
	return false;
}

bool32_t GParticleContainer::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(field_0x38);
		file.ReadPtr((GameThing**)&thing);
		file.ReadSafe((PSysBase*&)ParticleSystem);
		file.ReadSafe(Duration);
		file.ReadIt(ParticleStrength);
		return true;
	}
	return false;
}
