#include "MapCoordsMeters.h"
#include "GameTimeConstants.h"
#include "FireFly.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <d3dtypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GJUtils.h"
#include "MagicInfo.h"
#include "OneOffSpellSeed.h"
#include "Rand.h"
#include "Script.h"
#include "Setup.h"
#include "SingleMapFixedInfo.h"
#include "SpellSeedInfo.h"
#include "SpriteBank.h"
#include "Utils.h"

enum FIRE_FLY_STATE
{
	FIRE_FLY_STATE_HIDDEN = 0x0,
	FIRE_FLY_STATE_MILLING = 0x1,
	FIRE_FLY_STATE_GOING_TO_HIDE = 0x2,
	FIRE_FLY_STATE_GOING_TO_MILL = 0x3,
};

enum FIRE_FLY_VARIATION
{
	FIRE_FLY_VARIATION_FLIGHT_SPEED = 0x0,
	FIRE_FLY_VARIATION_BOB_SPEED = 0x1,
	FIRE_FLY_VARIATION_DRIFT_PHASE_X = 0x2,
	FIRE_FLY_VARIATION_DRIFT_PHASE_Z = 0x3,
	FIRE_FLY_VARIATION_DRIFT_PHASE_Y = 0x4,
	FIRE_FLY_VARIATION_BOB_PHASE_X = 0x5,
	FIRE_FLY_VARIATION_BOB_PHASE_Z = 0x6,
	FIRE_FLY_VARIATION_BOB_PHASE_Y = 0x7,
};

const float FireFlyDriftHeightScale = 0.5f;
const float FireFlyDriftRadius = 8.0f;
const float FireFlyDriftSpeedZ = 0.1f;
const float FireFlyDriftSpeedX = 0.1f;
const float FireFlyBobHeightScale = 0.5f;
const float FireFlyBobRadius = 1.0f;
const float FireFlyBobSpeedZ = 1.21f;
const float FireFlyBobSpeedX = 1.0f;
const float FireFlyFlightSpeedScale = 3.0f;
const float FireFlySpriteSize = 0.3f;
const float FireFlyDrawDistanceSq = 90000.0f;
const float FireFlyFadeDistanceSq = 10000.0f;

static float SpellRewardCumulativeProbs[MAGIC_TYPE_LAST];
static float SpellRewardProbs[MAGIC_TYPE_LAST];
static bool  SendOutPending = true;

static float RadianPeriod = 1.0f / (float)log(0.5);

// BW1W120 0052b1a0 BW1M119 inlined
static bool32_t IsHideObject(Object* object);
// BW1W120 0052b1d0 BW1M119 inlined
static bool32_t IsMillObject(Object* object);
// BW1W120 0052aea0 BW1M119 010dd7f0
static void Interp(const MapCoords& from, const MapCoords& to, float amount, MapCoords* result);

uint32_t FireFly::GetSaveType()
{
	return GAME_THING_TYPE_FIREFLY;
}

void FireFly::ReactToPhysicsImpact(PhysicsObject* physics_object, bool hit_ground) {}

bool FireFly::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t FireFly::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t FireFly::IsMoving() const
{
	return true;
}

char* FireFly::GetDebugText()
{
	return "FireFly:";
}

void FireFly::DrawAll() {}

void FireFly::OnClearMap()
{
	memset(SpellRewardProbs, 0, sizeof(SpellRewardProbs));
	SendOutPending = true;
}

FireFly* FireFly::Create(const MapCoords& coord)
{
	FireFly* fly = NEW(89) FireFly(MapCoords(coord));
	if (fly)
	{
		fly->CallVirtualFunctionsForCreation(MapCoords(coord));
	}
	return fly;
}

FireFly::FireFly(const MapCoords& coords) : Object(coords, &GSingleMapFixedInfo::Infos[MISC_INFO_FIREFLY])
{
	SetToZero();
	GGame::g_game->GameLists.FireFlies.AddToFirst(this);
}

FireFly::FireFly()
{
	SetToZero();
}

FireFly::~FireFly()
{
	if (Sprite != NULL)
	{
		SpriteBank::ReleaseSprite(Sprite);
	}
}

void FireFly::SetToZero()
{
	Sprite = NULL;
	State = FIRE_FLY_STATE_HIDDEN;
	Time = 0.0f;
	FlightProgress = 0.0f;
	FlightDuration = 0.5f;
	Wobble = 0.0f;
	Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED] = GAME_FLOAT_RAND(120, 0.8f) + 0.6f;
	Variation[FIRE_FLY_VARIATION_BOB_SPEED] = GAME_FLOAT_RAND(121, 0.8f) + 0.6f;
	Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_X] = GAME_FLOAT_RAND(123, TWO_PI);
	Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Z] = GAME_FLOAT_RAND(124, TWO_PI);
	Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Y] = GAME_FLOAT_RAND(125, TWO_PI);
	Variation[FIRE_FLY_VARIATION_BOB_PHASE_X] = GAME_FLOAT_RAND(127, TWO_PI);
	Variation[FIRE_FLY_VARIATION_BOB_PHASE_Z] = GAME_FLOAT_RAND(128, TWO_PI);
	Variation[FIRE_FLY_VARIATION_BOB_PHASE_Y] = GAME_FLOAT_RAND(129, TWO_PI);
	Flags |= FIRE_FLY_FLAG_SENT_HOME;
}

void FireFly::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.FireFlies.Remove(this);
	Object::ToBeDeleted(0);
}

void FireFly::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	HidePos = coords;
	PrevPos = coords;
	Sprite = SpriteBank::CreateSprite(1);
	if (Sprite != NULL)
	{
		static LH3DMaterial* material = NULL;
		if (material == NULL)
		{
			LH3DTexture* texture = GJUtils::CreateSharedTexture(".\\data\\textures\\S_SpriteSheet3.raw");
			material = LH3DRender::CreateMaterial(
				LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, texture);
		}
		Sprite->SetMaterial(material);
		Sprite->SetFrame(0x25);
		Sprite->SetSize(FireFlySpriteSize);
	}
}

void FireFly::FindLightToMillAt(const MapCoords& pos, MapCoords* result)
{
	Object* light = FindRandomMillObjectForFly(pos, 300.0f);
	if (light != NULL)
	{
		*result = light->Pos;
		result->altitude += light->GetHeight() + 2.0f;
	}
	else
	{
		*result = pos;
		result->SetMetersX(result->MetersX() + 15.0f);
		result->altitude = 4.0f;
	}
}

Object* FireFly::FindRandomMillObjectForFly(const MapCoords& pos, float radius)
{
	Object*   found = NULL;
	MapCoords coords = pos;
	int       size = (int)ceil(radius * 2 / MetresPerMapCell);
	int       count = size * size;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds() && GAME_RAND(202, 2) != 0)
		{
			for (Object* object = coords.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = coords.FindType(OBJECT_TYPE_ANY, object))
			{
				if (IsMillObject(object))
				{
					float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
					if (distance < radius || found == NULL)
					{
						found = object;
						if (GAME_RAND(213, 3) == 0)
						{
							break;
						}
					}
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

Object* FireFly::FindRandomHideObjectForFly(const MapCoords& pos, float radius)
{
	Object*   found = NULL;
	MapCoords coords = pos;
	int       size = (int)ceil(radius * 2 / MetresPerMapCell);
	int       count = size * size;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds() && GAME_RAND(238, 2) != 0)
		{
			for (Object* object = coords.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = coords.FindType(OBJECT_TYPE_ANY, object))
			{
				if (IsHideObject(object))
				{
					float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
					if (distance < radius || found == NULL)
					{
						found = object;
						if (GAME_RAND(250, 3) == 0)
						{
							break;
						}
					}
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

void FireFly::FindPlaceToHide(const MapCoords& pos, MapCoords* result)
{
	Object* hideObject = FindRandomHideObjectForFly(pos, 300.0f);
	if (hideObject != NULL)
	{
		*result = hideObject->Pos;
	}
	else
	{
		*result = pos;
		result->SetMetersX(result->MetersX() + 15.0f);
		result->altitude = 0.0f;
	}
}

void FireFly::GoMillAtPos(const MapCoords& pos)
{
	State = FIRE_FLY_STATE_GOING_TO_MILL;
	MillPos = pos;
	PrevPos = Pos;
	DrawPos = HidePos.GetLHPoint();
	FlightProgress = 0.0f;
	FlightDuration = GUtils::GetDistanceInMetres(MillPos, HidePos) /
	                 (FireFlyFlightSpeedScale * Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED]);
	if (FlightDuration <= 0.5f)
	{
		FlightDuration = 0.5f;
	}
}

void FireFly::GoHideAtPos(const MapCoords& pos)
{
	State = FIRE_FLY_STATE_GOING_TO_HIDE;
	HidePos = pos;
	FlightProgress = 0.0f;
	FlightDuration = GUtils::GetDistanceInMetres(MillPos, HidePos) /
	                 (FireFlyFlightSpeedScale * Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED]);
	if (FlightDuration <= 0.5f)
	{
		FlightDuration = 0.5f;
	}
}

inline void FireFly::DrawFly()
{
	if (State != FIRE_FLY_STATE_HIDDEN)
	{
		LHPoint camera;
		GGame::g_game->GetCamera()->GetPosition(camera);
		LHPoint offset = camera - DrawPos;
		float   distanceSq = offset * offset;
		if (distanceSq <= FireFlyDrawDistanceSq)
		{
			uint8_t alpha;
			if (distanceSq > FireFlyFadeDistanceSq)
			{
				alpha = (uint8_t)((1.0f - (distanceSq - FireFlyFadeDistanceSq) /
				                              (FireFlyDrawDistanceSq - FireFlyFadeDistanceSq)) *
				                  190.0f);
			}
			else
			{
				alpha = 190;
			}
			Sprite->colour = LH3DColor(RGBA_MAKE(0xff, 0xff, 0xff, alpha));
			UpdateDrawPos();
			Sprite->pos = DrawPos;
			Sprite->AddDrawing();
		}
	}
}

void FireFly::Draw()
{
	DrawFly();
}

void FireFly::UpdateDrawPos()
{
	Time = Time + LH3DTech::GetGameTimeInc() * 0.001f;
	float driftTime = Time * Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED];
	float driftAngleX =
		(float)fmod(driftTime * FireFlyDriftSpeedX + Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_X], TWO_PI);
	float driftAngleZ =
		(float)fmod(driftTime * FireFlyDriftSpeedZ + Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Z], TWO_PI);
	float bobTime = Time * Variation[FIRE_FLY_VARIATION_BOB_SPEED];
	float bobAngleX = (float)fmod(bobTime * FireFlyBobSpeedX + Variation[FIRE_FLY_VARIATION_BOB_PHASE_X], TWO_PI);
	float bobAngleZ = (float)fmod(bobTime * FireFlyBobSpeedZ + Variation[FIRE_FLY_VARIATION_BOB_PHASE_Z], TWO_PI);

	switch (State)
	{
	case FIRE_FLY_STATE_HIDDEN:
		Wobble = 0.0f;
		break;
	case FIRE_FLY_STATE_MILLING:
		Wobble = 1.0f;
		break;
	case FIRE_FLY_STATE_GOING_TO_HIDE:
		if (FlightProgress > 0.8f)
		{
			Wobble = 1.0f - (FlightProgress - 0.8f) / (1.0f - 0.8f);
		}
		else
		{
			Wobble = 1.0f;
		}
		break;
	case FIRE_FLY_STATE_GOING_TO_MILL:
		if (FlightProgress < 0.2f)
		{
			Wobble = FlightProgress / 0.2f;
		}
		else
		{
			Wobble = 1.0f;
		}
		break;
	}

	LHPoint bob(cos(bobAngleX) * cos(bobAngleZ) * FireFlyBobRadius,
	            sin(bobAngleZ) * FireFlyBobHeightScale * FireFlyBobRadius,
	            sin(bobAngleX) * cos(bobAngleZ) * FireFlyBobRadius);
	LHPoint drift(cos(driftAngleX) * cos(driftAngleZ) * FireFlyDriftRadius,
	              sin(driftAngleZ) * FireFlyDriftHeightScale * FireFlyDriftRadius,
	              sin(driftAngleX) * cos(driftAngleZ) * FireFlyDriftRadius);
	DrawPos = bob * Wobble + drift * Wobble;

	float   turnFraction = GGame::g_game->TurnFraction;
	LHPoint now = Pos.GetLHPoint();
	LHPoint before = PrevPos.GetLHPoint();
	LHPoint flown = (now - before) * turnFraction + before;
	DrawPos += flown;
}

void FireFly::ProcessFly()
{
	float elapsed = (float)GameInfo.MillisecondsPerGameTurn * 0.001f;
	switch (State)
	{
	case FIRE_FLY_STATE_HIDDEN:
		FlightProgress = 0.0f;
		break;
	case FIRE_FLY_STATE_MILLING:
		FlightProgress = 1.0f;
		break;
	case FIRE_FLY_STATE_GOING_TO_HIDE: {
		FlightProgress += elapsed / FlightDuration;
		if (FlightProgress >= 1.0f)
		{
			FlightProgress = 1.0f;
		}
		if (FlightProgress == 1.0f)
		{
			PrevPos = Pos;
			MoveMapObject(HidePos);
			State = FIRE_FLY_STATE_HIDDEN;
		}
		else
		{
			MapCoords newPos;
			float     eased = (3.0f - 2.0f * FlightProgress) * FlightProgress * FlightProgress;
			Interp(MillPos, HidePos, eased, &newPos);
			PrevPos = Pos;
			MoveMapObject(newPos);
		}
		break;
	}
	case FIRE_FLY_STATE_GOING_TO_MILL: {
		FlightProgress += elapsed / FlightDuration;
		if (FlightProgress >= 1.0f)
		{
			FlightProgress = 1.0f;
		}
		if (FlightProgress == 1.0f)
		{
			PrevPos = Pos;
			MoveMapObject(MillPos);
			State = FIRE_FLY_STATE_MILLING;
		}
		else
		{
			MapCoords newPos;
			float     eased = (3.0f - 2.0f * FlightProgress) * FlightProgress * FlightProgress;
			Interp(HidePos, MillPos, eased, &newPos);
			PrevPos = Pos;
			MoveMapObject(newPos);
		}
		break;
	}
	}
}

static bool32_t IsHideObject(Object* object)
{
	if (object->IsRock())
	{
		return true;
	}
	return object->IsAnyKindOfTree() != false;
}

static bool32_t IsMillObject(Object* object)
{
	if (object->IsAbode())
	{
		return true;
	}
	return object->IsStreetLight() != false;
}

static void Interp(const MapCoords& from, const MapCoords& to, float amount, MapCoords* result)
{
	MapCoords to_copy = to;
	MapCoords from_copy = from;
	LHPoint   end = to_copy.GetLHPoint();
	LHPoint   start = from_copy.GetLHPoint();
	*result = MapCoords((end - start) * amount + start);
}

void FireFly::SendAllOutOnce()
{
	for (int i = GGame::g_game->GameLists.FireFlies.count; i < GGame::g_game->MaxFireFlies; i++)
	{
		if (GAME_RAND(494, 2) != 0)
		{
			if (GGame::g_game->GameLists.trees.count != 0)
			{
				int index = GAME_RAND(499, GGame::g_game->GameLists.trees.count);
				Create(GGame::g_game->GameLists.trees.GetAtPosition(index)->Pos);
			}
		}
		else if (GGame::g_game->GameLists.multi_map_fixed.count != 0)
		{
			int                           index = GAME_RAND(508, GGame::g_game->GameLists.multi_map_fixed.count);
			LHLinkedNode<MultiMapFixed*>* node = GGame::g_game->GameLists.multi_map_fixed.GetNodeAtPosition(index);
			while (node != NULL && !node->payload->IsRock())
			{
				node = node->next.Get();
			}
			if (node != NULL)
			{
				Create(node->payload->Pos);
			}
		}
	}
}

void FireFly::SendAllOut()
{
	FireFly* fly = GGame::g_game->GameLists.FireFlies.head;
	if (fly != NULL && (fly->Flags & FIRE_FLY_FLAG_SENT_HOME))
	{
		bool32_t   orphaned = true;
		MapCoords* flyPos = &fly->Pos;
		for (Object* object = flyPos->GetFirstObjectFixed(); object != NULL;
		     object = object->GetMapChild(*flyPos->ToMap()))
		{
			if (IsHideObject(object) && object->Pos == *flyPos)
			{
				orphaned = false;
			}
			if (object != fly)
			{
				FireFly* other = dynamic_cast<FireFly*>(object);
				if (other != NULL && other->Pos == *flyPos)
				{
					fly->ToBeDeleted(0);
					return;
				}
			}
		}
		if (orphaned)
		{
			fly->ToBeDeleted(0);
		}
		else
		{
			MapCoords millPos;
			FindLightToMillAt(*flyPos, &millPos);
			fly->GoMillAtPos(millPos);
			fly->Flags &= ~FIRE_FLY_FLAG_SENT_HOME;
			GGame::g_game->GameLists.FireFlies.Remove(fly);
			GGame::g_game->GameLists.FireFlies.AddToLast(fly);
		}
	}
}

void FireFly::SendAllHome()
{
	FireFly* fly = GGame::g_game->GameLists.FireFlies.head;
	if (fly != NULL && (fly->Flags & FIRE_FLY_FLAG_SENT_HOME) != FIRE_FLY_FLAG_SENT_HOME)
	{
		MapCoords hidePos;
		FindPlaceToHide(fly->Pos, &hidePos);
		fly->GoHideAtPos(hidePos);
		fly->Flags |= FIRE_FLY_FLAG_SENT_HOME;
		GGame::g_game->GameLists.FireFlies.Remove(fly);
		GGame::g_game->GameLists.FireFlies.AddToLast(fly);
	}
}

void FireFly::SetSpellRewardProbability(MAGIC_TYPE type, float probability)
{
	if (type >= 0 && type < MAGIC_TYPE_LAST)
	{
		SpellRewardProbs[type] = probability;
		float total = 0.0f;
		for (int i = 0; i < MAGIC_TYPE_LAST; i++)
		{
			total += SpellRewardProbs[i];
			SpellRewardCumulativeProbs[i] = total;
		}
	}
}

void FireFly::SaveSpellRewardProbs(LHOSFile& file)
{
	char text[200];
	for (int i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_FIRE_FLY_SPELL_REWARD_PROB),
		        GMagicInfo::Infos[i]->GetMagicInfoText(), (double)SpellRewardProbs[i]);
		file.Write(text, strlen(text), NULL);
	}
}

void FireFly::ProcessAll()
{
	if (GameInfo.GetVisualTime() > 12.0f && LH3DSky::Time2SkyType(GameInfo.GetVisualTime()) > 1.0)
	{
		if (SendOutPending)
		{
			SendAllOutOnce();
		}
		SendAllOut();
		SendOutPending = false;
	}
	else if (GameInfo.GetVisualTime() < 12.0f && LH3DSky::Time2SkyType(GameInfo.GetVisualTime()) < 1.0)
	{
		SendAllHome();
		SendOutPending = true;
	}
	FOREACH_LH_LIST_HEAD(FireFly, fly, GGame::g_game->GameLists.FireFlies) fly->ProcessFly();
}

bool32_t FireFly::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(State);
		file.WriteIt(HidePos);
		file.WriteIt(MillPos);
		file.WriteIt(PrevPos);
		file.WriteIt(DrawPos);
		file.WriteIt(Time);
		file.WriteIt(Wobble);
		file.WriteIt(FlightProgress);
		file.WriteIt(FlightDuration);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_BOB_SPEED]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_X]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Z]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Y]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_X]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_Z]);
		file.WriteIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_Y]);
		file.WriteIt(Flags);
		file.WriteArray(SpellRewardCumulativeProbs, MAGIC_TYPE_LAST);
		file.WriteArray(SpellRewardProbs, MAGIC_TYPE_LAST);
		file.WriteIt(SendOutPending);
		return true;
	}
	return false;
}

bool32_t FireFly::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(State);
		file.ReadIt(HidePos);
		file.ReadIt(MillPos);
		file.ReadIt(PrevPos);
		file.ReadIt(DrawPos);
		file.ReadIt(Time);
		file.ReadIt(Wobble);
		file.ReadIt(FlightProgress);
		file.ReadIt(FlightDuration);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_FLIGHT_SPEED]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_BOB_SPEED]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_X]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Z]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_DRIFT_PHASE_Y]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_X]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_Z]);
		file.ReadIt(Variation[FIRE_FLY_VARIATION_BOB_PHASE_Y]);
		file.ReadIt(Flags);
		file.ReadArray(SpellRewardCumulativeProbs);
		file.ReadArray(SpellRewardProbs);
		file.ReadIt(SendOutPending);
		return true;
	}
	return false;
}

uint32_t FireFly::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char coordText[100];
	char text[200];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FIRE_FLY),
		        relative.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
