#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "JPSysInterface.h"

#include "ColourConstants.h"
#include "HalfLifeConstants.h"

#include <string.h> /* For strlen */

#include "Game.h"         /* For class GGame */
#include "GJBaseUtils.h"  /* For class GJArray */
#include "PSysFileData.h" /* For class PSysFileData */
#include "PSysGlobal.h"   /* For class PSysGlobal */
#include "Spell.h"        /* For class Spell */

#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For struct LH3DCameraChecker */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For FloatToInt */

long     PSysGlobal::CitadelHeartBeamMesh = PSYS_BEAM_MESH_INDEX;
long     PSysGlobal::TownCentreBeamMesh = PSYS_BEAM_MESH_INDEX;
bool32_t PSysGlobal::DrawParticles = true;
bool32_t PSysGlobal::DrawSprites = true;
bool32_t PSysGlobal::DrawObjects = true;
bool32_t PSysGlobal::RotateSprites = true;
bool32_t PSysGlobal::DrawManagers = true;
bool32_t PSysGlobal::DrawChainTriangles = true;
bool32_t PSysGlobal::DrawChains = true;
bool32_t PSysGlobal::AnimateUVs = true;
bool32_t PSysGlobal::ZSortObjects = true;
bool32_t PSysGlobal::LightMeshesWithSun = true;
bool32_t PSysGlobal::FaceCameraVolBlendMeshes = true;
bool32_t PSysGlobal::DrawAtoms = true;
bool32_t PSysGlobal::InterpolateAtoms = true;

static GJArray<PSysFileData*> FileData;
static GJArray<const char*>   FileNames;
static bool                   FileNamesInitialised;
static bool32_t               ReloadFileData;

uint32_t PSysInterface::PSysCheckSum;

bool32_t PSysGlobal::WireframeMeshes;
bool32_t PSysGlobal::FadeMeshEdges;
bool32_t PSysGlobal::ChainSharpJoints;
bool32_t PSysGlobal::ChainUseUpVector;

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

void GJPSysInterface::InitFileNames()
{
	if (FileNamesInitialised)
	{
		return;
	}
	FileData.SetSize(PARTICLE_TYPE_LAST);
	FileData.FillWith(FileData.GetSize(), NULL);
	FileNames.SetSize(PARTICLE_TYPE_LAST);
	FileNames.FillWith(FileNames.GetSize(), "");
	FileNames[PARTICLE_TYPE_KB_TEST] = PSYS_SPELL_FILES_DIRECTORY "SF_Fireworks2.txt";
	FileNames[PARTICLE_TYPE_SPELL_SELECTION] = PSYS_SPELL_FILES_DIRECTORY "SF_SpellSelection.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM] = PSYS_SPELL_FILES_DIRECTORY "SF_SimpleBeam.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_ON_CITADEL] = PSYS_SPELL_FILES_DIRECTORY "SF_SimpleBeamCitadel.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_CREATURE_SWAP] = PSYS_SPELL_FILES_DIRECTORY "SF_SimpleBeamCreatureSwap.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES] = PSYS_SPELL_FILES_DIRECTORY "SF_Butterflies.txt";
	FileNames[PARTICLE_TYPE_FLIES] = PSYS_SPELL_FILES_DIRECTORY "SF_Flies.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES_ON_OBJECT] = PSYS_SPELL_FILES_DIRECTORY "SF_ButterfliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLIES_ON_OBJECT] = PSYS_SPELL_FILES_DIRECTORY "SF_FliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL] = PSYS_SPELL_FILES_DIRECTORY "SF_FlockFlyingCastEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD] = PSYS_SPELL_FILES_DIRECTORY "SF_FlockFlyingCastGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL] = PSYS_SPELL_FILES_DIRECTORY "SF_FlockFlyingRainEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD] = PSYS_SPELL_FILES_DIRECTORY "SF_FlockFlyingRainGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_GROUND_DUST] = PSYS_SPELL_FILES_DIRECTORY "SF_FlockGroundDust.txt";
	FileNames[PARTICLE_TYPE_BONFIRE] = PSYS_SPELL_FILES_DIRECTORY "SF_Bonfire.txt";
	FileNames[PARTICLE_TYPE_SMOKE] = PSYS_SPELL_FILES_DIRECTORY "SF_Smoke.txt";
	FileNames[PARTICLE_TYPE_EVIL_SMOKE] = PSYS_SPELL_FILES_DIRECTORY "SF_EvilSmoke.txt";
	FileNames[PARTICLE_TYPE_STEAM] = PSYS_SPELL_FILES_DIRECTORY "SF_Steam.txt";
	FileNames[PARTICLE_TYPE_BANG] = PSYS_SPELL_FILES_DIRECTORY "SF_SmokeExplode.txt";
	FileNames[PARTICLE_TYPE_FLASH] = PSYS_SPELL_FILES_DIRECTORY "SF_Flash.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPickUpFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_POISONED] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPickUpFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_FISH] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPickUpFoodFish.txt";
	FileNames[PARTICLE_TYPE_WOOD_PICKUP] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPickUpWood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPutDownFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN_POISONED] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPutDownFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_WOOD_PUTDOWN] = PSYS_SPELL_FILES_DIRECTORY "SF_MultiPutDownWood.txt";
	FileNames[PARTICLE_TYPE_TOWN_BELIEF] = PSYS_SPELL_FILES_DIRECTORY "SF_TownBelief.txt";
	FileNames[PARTICLE_TYPE_CREATURE_GESTURE] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureGestureChain.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_TeleportOnHolder.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_TeleportInHand.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_VORTEX] = PSYS_SPELL_FILES_DIRECTORY "SF_TeleportVortex.txt";
	FileNames[PARTICLE_TYPE_VILLAGER_TELEPORT] = PSYS_SPELL_FILES_DIRECTORY "SF_TeleportVillager.txt";
	FileNames[PARTICLE_TYPE_SPELLDISPENSER_VORTEX] = PSYS_SPELL_FILES_DIRECTORY "SF_SpellDispenserVortex.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OBJECT_MOVER] =
		PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexObjectMover.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_LIGHTMAP] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexLightMap.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_BEFORE] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_AFTER] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexInAfter.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_BEFORE] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_AFTER] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVortexOutAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_BEFORE] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVolcanoBefore.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_AFTER] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVolcanoAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_LIGHTMAP] = PSYS_SPELL_FILES_DIRECTORY "SF_LandscapeVolcanoLightMap.txt";
	FileNames[PARTICLE_TYPE_FIREWORK] = PSYS_SPELL_FILES_DIRECTORY "SF_FireWorks.txt";
	FileNames[PARTICLE_TYPE_PLAYER_ICON_FOUNTAIN] = PSYS_SPELL_FILES_DIRECTORY "SF_PlayerIconFountain.txt";
	FileNames[PARTICLE_TYPE_SPELL_FAIL] = PSYS_SPELL_FILES_DIRECTORY "SF_FailedApply.txt";
	FileNames[PARTICLE_TYPE_GRIP_LANDSCAPE] = PSYS_SPELL_FILES_DIRECTORY "SF_GripLandscape.txt";
	FileNames[PARTICLE_TYPE_MAGIC_OBJECT_CREATED] = PSYS_SPELL_FILES_DIRECTORY "SF_MagicObjectCreated.txt";
	FileNames[PARTICLE_TYPE_OBJECT_APPEAR] = PSYS_SPELL_FILES_DIRECTORY "SF_MagicObjectCreated2.txt";
	FileNames[PARTICLE_TYPE_CREATURE_TARGET] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureTarget.txt";
	FileNames[PARTICLE_TYPE_CREATURE_CAST_VISUAL] = PSYS_SPELL_FILES_DIRECTORY "SF_SimpleBeamCreatureCast.txt";
	FileNames[PARTICLE_TYPE_FOREST_CREATED] = PSYS_SPELL_FILES_DIRECTORY "SF_ForestCreated.txt";
	FileNames[PARTICLE_TYPE_SINGING_STONES_HEAL] = PSYS_SPELL_FILES_DIRECTORY "SF_SingingStonesHeal.txt";
	FileNames[PARTICLE_TYPE_PILEFOOD_SPEEDUP] = PSYS_SPELL_FILES_DIRECTORY "SF_SparklesFromObject.txt";
	FileNames[PARTICLE_TYPE_HIGHLIGHT_ON_OBJECT] = PSYS_SPELL_FILES_DIRECTORY "SF_HighlightOnObject.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_OBJECT] = PSYS_SPELL_FILES_DIRECTORY "SF_VolFXArtifact.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX] = PSYS_SPELL_FILES_DIRECTORY "SF_VolFX.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_CITADEL] = PSYS_SPELL_FILES_DIRECTORY "SF_VolFXCitadel.txt";
	FileNames[PARTICLE_TYPE_ON_FIRE] = PSYS_SPELL_FILES_DIRECTORY "SF_OnFire.txt";
	FileNames[PARTICLE_TYPE_EXPLODE_OBJECT] = PSYS_SPELL_FILES_DIRECTORY "SF_ExplodeObject.txt";
	FileNames[PARTICLE_TYPE_MANA_PATH] = PSYS_SPELL_FILES_DIRECTORY "SF_ManaPathNew.txt";
	FileNames[PARTICLE_TYPE_BELIEF_SPRITE] = PSYS_SPELL_FILES_DIRECTORY "SF_BeliefSprite.txt";
	FileNames[PARTICLE_TYPE_GESTURE] = PSYS_SPELL_FILES_DIRECTORY "SF_Gesture.txt";
	FileNames[PARTICLE_TYPE_GESTURE_LOCAL] = PSYS_SPELL_FILES_DIRECTORY "SF_GestureChain.txt";
	FileNames[PARTICLE_TYPE_LEAVES] = PSYS_SPELL_FILES_DIRECTORY "SF_Forest.txt";
	FileNames[PARTICLE_TYPE_SHIELD] = PSYS_SPELL_FILES_DIRECTORY "SF_DefenseSphere.txt";
	FileNames[PARTICLE_TYPE_PHYSICAL_SHIELD_FX] = PSYS_SPELL_FILES_DIRECTORY "SF_PhysicalShieldFX.txt";
	FileNames[PARTICLE_TYPE_SHIELD_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_DefenseSphereOnHolder.txt";
	FileNames[PARTICLE_TYPE_SHIELD_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_DefenseSphereInHand.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_BeamExplosionSingle.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_BeamExplosionMany.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_TWO] = PSYS_SPELL_FILES_DIRECTORY "SF_BeamExplosionLoads.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_CITADEL] = PSYS_SPELL_FILES_DIRECTORY "SF_BeamExplosionCitadel.txt";
	FileNames[PARTICLE_TYPE_BEAM_EXPLOSION_FX] = PSYS_SPELL_FILES_DIRECTORY "SF_BeamExplosionFX.txt";
	FileNames[PARTICLE_TYPE_WOOD] = PSYS_SPELL_FILES_DIRECTORY "SF_Wood.txt";
	FileNames[PARTICLE_TYPE_FIREBALL] = PSYS_SPELL_FILES_DIRECTORY "SF_FireBallThrow.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_FireBallThrowPU.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_TWO] = PSYS_SPELL_FILES_DIRECTORY "SF_FireBallThrowPU2.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_FireBallInHand.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_FireBallOnHolder.txt";
	FileNames[PARTICLE_TYPE_HEAL] = PSYS_SPELL_FILES_DIRECTORY "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_FX] = PSYS_SPELL_FILES_DIRECTORY "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_HealChakraPU.txt";
	FileNames[PARTICLE_TYPE_HEAL_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_HealChakraInHand.txt";
	FileNames[PARTICLE_TYPE_HEAL_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_HealChakraOnHolder.txt";
	FileNames[PARTICLE_TYPE_FOOD] = PSYS_SPELL_FILES_DIRECTORY "SF_Food.txt";
	FileNames[PARTICLE_TYPE_FOOD_POISONED] = PSYS_SPELL_FILES_DIRECTORY "SF_Food.txt";
	FileNames[PARTICLE_TYPE_WATER] = PSYS_SPELL_FILES_DIRECTORY "SF_Water.txt";
	FileNames[PARTICLE_TYPE_WATER_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_WaterPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_WaterInHand.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_WaterInHandPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_WaterOnHolder.txt";
	FileNames[PARTICLE_TYPE_STORM_CAST] = PSYS_SPELL_FILES_DIRECTORY "SF_StormCast.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningStormInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_ONE] =
		PSYS_SPELL_FILES_DIRECTORY "SF_LightningStormInHandPU1.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_TWO] =
		PSYS_SPELL_FILES_DIRECTORY "SF_LightningStormInHandPU2.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningStormOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningBolt.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_ONE] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_TWO] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_ONE] =
		PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltInHandPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_TWO] =
		PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltInHandPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_ON_HOLDER] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningBoltOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_SINGLE_STRIKE] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningSingleStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STRIKE] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING] = PSYS_SPELL_FILES_DIRECTORY "SF_LightningStormPush.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_PHYSICAL] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellGeneric.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellItch.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_IN_HAND] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellItchInHand.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_ON_HOLDER] =
		PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellItchOnHolder.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_GLINTS] =
		PSYS_SPELL_FILES_DIRECTORY "SF_ScriptHighlightGlintsGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_GLINTS] =
		PSYS_SPELL_FILES_DIRECTORY "SF_ScriptHighlightGlintsSilver.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_BRONZE_GLINTS] =
		PSYS_SPELL_FILES_DIRECTORY "SF_ScriptHighlightGlintsBronze.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_ACTIVE] =
		PSYS_SPELL_FILES_DIRECTORY "SF_ScriptHighlightActiveGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_ACTIVE] =
		PSYS_SPELL_FILES_DIRECTORY "SF_ScriptHighlightActiveSilver.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellFreeze.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE_ON_HOLDER] =
		PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellFreezeOnHolder.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION] = PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellCompassion.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION_ON_HOLDER] =
		PSYS_SPELL_FILES_DIRECTORY "SF_CreatureSpellCompassionOnHolder.txt";
	FileNames[PARTICLE_TYPE_SEE_THIS_BEAM] = PSYS_SPELL_FILES_DIRECTORY "SF_SeeThisBeam.txt";
	FileNames[PARTICLE_TYPE_TICKER_TAPE] = PSYS_SPELL_FILES_DIRECTORY "SF_TickerTape.txt";
	FileNamesInitialised = true;
}

PSysFileData* GJPSysInterface::GetOrCreatePSysFileData(PARTICLE_TYPE particle_type)
{
	InitFileNames();
	if (FileData[particle_type] == NULL || ReloadFileData)
	{
		LoadFileData(particle_type);
	}
	return FileData[particle_type];
}

void GJPSysInterface::LoadFileData(PARTICLE_TYPE particle_type)
{
	if (particle_type == PARTICLE_TYPE_NONE)
	{
		return;
	}
	InitFileNames();
	const char* file_name = FileNames[particle_type];
	if (strlen(file_name) == 0)
	{
		return;
	}
	if ((FileData[particle_type] == NULL || ReloadFileData) && particle_type != PARTICLE_TYPE_MAGICBALL &&
	    file_name != NULL)
	{
		FileData[particle_type] = NEW(335) PSysFileData;
		FileData[particle_type]->LoadFromFile(particle_type, FileNames[particle_type]);
	}
	if (FileData[particle_type] != NULL)
	{
		FileData[particle_type]->PreLoadData();
	}
}

GJPSysInterface* GJPSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                         const LHPoint& velocity, float strength,
                                         PSysInterface::NET_GAME_TYPE game_type)
{
	if (particle_type == PARTICLE_TYPE_NONE)
	{
		return NULL;
	}
	InitFileNames();
	if (FileData[particle_type] == NULL || ReloadFileData)
	{
		LoadFileData(particle_type);
	}
	if (FileData[particle_type] == NULL)
	{
		return NULL;
	}
	GJPSysInterface* psys = NEW(372) GJPSysInterface(*FileData[particle_type], spell);
	if (psys != NULL)
	{
		psys->SetOrigin(position);
		psys->manager->UseGameRand = game_type == NET_GAME_TYPE_GAME;
		if (spell != NULL)
		{
			psys->SetPlayer(spell->GetPlayer());
		}
		psys->manager->Magnitude = strength;
		psys->manager->SetInitialVelocity(velocity);
		psys->manager->Start();
	}
	return psys;
}

void PSysGlobal::StartCameraShake(LHPoint pos, float radius, float amplitude, float duration)
{
	LH3DCameraChecker::Create(radius, pos, amplitude, FloatToInt(duration * PSYS_MILLISECONDS_PER_SECOND), false);
}

void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
}
