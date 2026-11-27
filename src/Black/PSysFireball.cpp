#include "MagicFireBall.h"
#include "MagicFireBallInfo.h"

#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include <chlasm/LHSample.h>                         /* For LH_SAMPLE_G_FIREBALLPAST_01 */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Audio.h"           /* For class GAudio */
#include "Camera.h"          /* For GCamera::GetPosition */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Global.h"          /* For struct GGlobal */
#include "Interface.h"       /* For GInterface::SendInvisibleDrawCollision */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Landscape.h"       /* For GLandscape::ConvertLandscapePointToMapCoord */
#include "PSysAtomCore.h"    /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"     /* For class PSysManager */
#include "PSysRules.h"       /* For class AttatchFireBallToAtom */
#include "Spell.h"           /* For class Spell */
#include "SpellSeed.h"       /* For class SpellSeed */
#include "SpellSeedInfo.h"   /* For class GSpellSeedInfo */

#define NUM_FIREBALL_PAST_SAMPLES       5
#define FIREBALL_PAST_DISTANCE_SQUARED  1600.0f
#define FIREBALL_PAST_MIN_SPEED_SQUARED 400.0f
#define FIREBALL_COLLISION_MIN_ALPHA    30

const float FireBallRadiusScale = 1.0f;
const float FireBallHeatCapacityScale = 0.0625f;

GMagicFireBallInfo GMagicFireBallInfo::Infos[MAGIC_FIREBALL_TYPE_LAST];

void MagicFireBall::DrawAll()
{
	DrawCollisions();
}

void MagicFireBall::DrawCollisions()
{
	FOREACH_LH_LIST_HEAD(MagicFireBall, fireBall, GGame::g_game->GameLists.MagicFireBalls)
	{
		fireBall->DrawCollision();
	}
}

MagicFireBall* MagicFireBall::Create(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* core)
{
	MagicFireBall* fireBall = NEW(46) MagicFireBall(coords, info, core);
	if (fireBall != NULL)
	{
		fireBall->CallVirtualFunctionsForCreation(coords);
		Spell* spell = (Spell*)core->Collection->Manager->OwnerSpell;
		fireBall->SetTemperature(core->Collection->Manager->ProcessInfo.Strength * info->InitialTemperature,
		                         spell ? spell->creator : NULL);
		fireBall->CooledByRain = spell ? !spell->IsScriptCasting() : true;
	}
	return fireBall;
}

MagicFireBall::MagicFireBall()
{
	SetToZero();
}

MagicFireBall::MagicFireBall(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* core)
	: Object(coords, info)
{
	SetToZero();
	GGame::g_game->GameLists.MagicFireBalls.AddToFirst(this);
	Core = core;
}

void MagicFireBall::SetToZero()
{
	Core = NULL;
	CooledByRain = true;
}

MagicFireBall::~MagicFireBall() {}

GPlayer* MagicFireBall::GetPlayer()
{
	if (Core != NULL)
	{
		return Core->Collection->Manager->GetPlayer();
	}
	return GGame::g_game->GetNeutralPlayer();
}

void MagicFireBall::ToBeDeleted(bool32_t delete_now)
{
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		if (Core != NULL)
		{
			const AttatchFireBallToAtom* modifier;
			Core->Collection->FindModifier(modifier);
			if (modifier != NULL)
			{
				BaseAtomModifierData* data;
				for (data = Core->ModifierData.Head(); data != NULL; data = data->Next)
				{
					if (data->Modifier == modifier)
					{
						break;
					}
				}
				if (data != NULL)
				{
					((AttatchFireBallToAtom::AtomData*)data)->FireBall = NULL;
				}
			}
			Core->Collection->DeleteFromAtomList(Core);
		}
		GGame::g_game->GameLists.MagicFireBalls.Remove(this);
		Object::ToBeDeleted(delete_now);
	}
}

void MagicFireBall::InsertMapObject() {}

float MagicFireBall::Get2DRadius()
{
	return GetScale() * FireBallRadiusScale;
}

float MagicFireBall::GetHeight()
{
	return Get2DRadius();
}

float MagicFireBall::GetHeatCapacity()
{
	float radius = Get2DRadius();
	float capacity = (radius * radius) * FireBallHeatCapacityScale;
	capacity *= Object::GetHeatCapacity();
	capacity *= Core ? Core->Collection->Manager->ProcessInfo.Strength : 1.0f;
	return capacity;
}

void MagicFireBall::GetFireGPHXDrawn(bool* param_1, bool* param_2, bool* param_3, bool* param_4)
{
	*param_1 = false;
	*param_3 = true;
	*param_2 = false;
	*param_4 = false;
}

float MagicFireBall::GetRainCoolingMultiplier()
{
	if (CooledByRain)
	{
		return Object::GetRainCoolingMultiplier();
	}
	return 0.0f;
}

bool32_t MagicFireBall::ValidForPlaceInHand(GInterfaceStatus* status)
{
	bool32_t valid = true;
	if (status != NULL && status->GetPlayer() == GetPlayer())
	{
		valid = false;
	}
	return valid;
}

bool32_t MagicFireBall::DeleteAndPutIntoSpellSeed(SpellSeed* seed)
{
	seed->PSysPower *= GetInfo()->SpellSeedPowerBoost + 1.0f;
	ToBeDeleted(false);
	return true;
}

uint32_t MagicFireBall::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

uint32_t MagicFireBall::InterfaceTap(GInterfaceStatus* status)
{
	if (PutSpellSeedInHand(status) == true)
	{
		ToBeDeleted(false);
		return true;
	}
	return false;
}

bool32_t MagicFireBall::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (PutSpellSeedInHand(status))
	{
		ToBeDeleted(false);
	}
	return false;
}

bool32_t MagicFireBall::PutSpellSeedInHand(GInterfaceStatus* status)
{
	if (status->IsHandReadyForObject() && ValidForPlaceInHand(status))
	{
		SpellSeed* seed =
			SpellSeed::Create(Pos, &GSpellSeedInfo::Infos[SPELL_SEED_TYPE_FIRE], status, POWER_UP_TYPE_NONE, 1.0f);
		if (seed != NULL)
		{
			status->PlaceObjectInMagicHand(seed);
			seed->SetWaitBeforeActive(false);
			POWER_UP_TYPE powerUp = seed->PowerUp;
			seed->AddToChantStore(seed->GetChantNeededForSpellSeed(powerUp));
			return true;
		}
	}
	return false;
}

void MagicFireBall::Draw() {}

void MagicFireBall::DrawCollision()
{
	if (Core != NULL && Core->GetAlpha() > FIREBALL_COLLISION_MIN_ALPHA)
	{
		LHPoint pos = Core->LastDrawPosInfo.Transform.GetPos();
		float   radius = Core->GetCombinedScale();
		GGame::g_game->MyInterface();
		GInterface::SendInvisibleDrawCollision(this, &pos, radius);
	}
	if (fire_effect.Get() != NULL)
	{
		DrawFireEffect();
	}
}

AttatchFireBallToAtom::AtomData::~AtomData()
{
	MagicFireBall* fireBall = FireBall.Get();
	if (fireBall != NULL)
	{
		fireBall->Core = NULL;
		fireBall->ToBeDeleted(false);
	}
}

bool AttatchFireBallToAtom::ModifyAtomCollection(AtomCollection* collection) const
{
	for (AtomCore* core = collection->Atoms.Head(); core != NULL; core = core->Next)
	{
		AtomData* data;
		core->GetModifierData(this, data);
		if (data->FirstUpdate)
		{
			data->FirstUpdate = false;
			MapCoords coords;
			GLandscape::ConvertLandscapePointToMapCoord(core->GetLocalPos(), coords);
			POWER_UP_TYPE       powerUp = collection->Manager->GetPowerUpLevel();
			MAGIC_FIREBALL_TYPE type = MAGIC_FIREBALL_TYPE_NORMAL;
			if (powerUp == POWER_UP_TYPE_ONE)
			{
				type = (MAGIC_FIREBALL_TYPE)(MAGIC_FIREBALL_TYPE_PU1 + powerUp);
			}
			data->FireBall = MagicFireBall::Create(coords, &GMagicFireBallInfo::Infos[type], core);
		}
		if (data->FireBall.Pointer != NULL)
		{
			data->FireBall.IsValid();
		}
		MagicFireBall* fireBall = data->FireBall.Get();
		if (fireBall != NULL)
		{
			LHPoint pos = core->GetLocalPos();
			GLandscape::ConvertLandscapePointToMapCoord(pos, fireBall->Pos);
			fireBall->Pos.SetAltitude(pos.y - LH3DIsland::GetAltitude(fireBall->Pos));
			fireBall->SetScale(core->GetCombinedScale());
			if (fireBall->GetTemperature() < fireBall->GetInfo()->ExtinguishTemperature)
			{
				core->HasBeenDeflected = true;
			}
			LHPoint cameraPos;
			GGame::g_game->GetCamera()->GetPosition(cameraPos);
			if ((core->LastDrawPosInfo.Transform.GetPos() - cameraPos).GetNormeSq() < FIREBALL_PAST_DISTANCE_SQUARED &&
			    (core->DrawPosInfo.Transform.GetPos() - cameraPos).GetNormeSq() > FIREBALL_PAST_DISTANCE_SQUARED &&
			    core->Velocity.GetNormeSq() > FIREBALL_PAST_MIN_SPEED_SQUARED)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL, GetTickCount() % NUM_FIREBALL_PAST_SAMPLES + LH_SAMPLE_G_FIREBALLPAST_01,
					LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
			}
		}
	}
	return true;
}

bool32_t MagicFireBall::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteSafe(Core);
		file.WriteSafe((uint8_t&)CooledByRain);
		return true;
	}
	return false;
}

bool32_t MagicFireBall::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadSafe(Core);
		file.ReadSafe((uint8_t&)CooledByRain);
		return true;
	}
	return false;
}
