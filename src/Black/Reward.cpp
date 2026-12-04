#include "GameTimeConstants.h"
#include "Reward.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "RewardInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Town.h"
#include "Player.h"
#include "Game.h"
#include "Landscape.h"
#include "Game3DObject.h"
#include "Global.h"
#include "Audio.h"
#include "InterfaceStatus.h"
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For LH3DCameraChecker::Create */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>       /* For struct LH3DSubMesh */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>          /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F */
#include <Lionhead/LH3DLib/development/LHRandom.h>          /* For Random */
#include <chlasm/LHSample.h>                                /* For LH_SAMPLE_G_PLANTSCAFFOLD_01 */
#include <chlasm/AudioSFX.h>                                /* For AUDIO_SFX_BANK_TYPE_IN_GAME */

Reward*   Reward::FirstReward;
LH3DMesh* Reward::ChestMesh;
LH3DMesh* Reward::OpeningMesh;
LH3DAnim* Reward::OpeningAnimation;

const float RewardColourRed = 212.0f;
const float RewardDustTimeScale = 0.0001f;
const float RewardWeight = 788.0f;

GRewardProgress GRewardProgress::InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];
GRewardInfo     GRewardInfo::Infos[REWARD_OBJECT_INFO_LAST];
GRewardProgress GRewardProgress::InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];

Reward::Reward()
{
	NextReward = FirstReward;
	FirstReward = this;
}

uint32_t Reward::GetSaveType()
{
	return GAME_THING_TYPE_REWARD;
}

void Reward::PhysicsEditorCreate(int param_1) {}

bool32_t Reward::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

uint32_t Reward::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_134;
}

GBaseInfo* GRewardInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_OBJECT_INFO_LAST;
	return Infos;
}

GBaseInfo* GRewardProgress::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_INFO_PROGRESS_GOOD_LAST;
	return InfosGood;
}

SCRIPT_OBJECT_TYPE Reward::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_REWARD;
}

char* Reward::GetDebugText()
{
	return "Reward:";
}

void Reward::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Reward::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&AttachedThing);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(Alignment);
		file.ReadIt(Active);
		file.ReadIt(field_0x80);
		file.ReadIt(State);
		file.ReadIt(ReachedFloor);
		file.ReadIt(InsertPending);
		file.ReadIt(FallTime);
		file.ReadIt(field_0x98);
		file.ReadIt(SavedValue);
		file.ReadIt(DustTimer);
		return true;
	}
	return false;
}

bool32_t Reward::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr(AttachedThing);
		file.WritePtr(Player);
		file.WritePtr(town);
		file.WriteIt(Alignment);
		file.WriteIt(Active);
		file.WriteIt(field_0x80);
		file.WriteIt(State);
		file.WriteIt(ReachedFloor);
		file.WriteIt(InsertPending);
		file.WriteIt(FallTime);
		file.WriteIt(field_0x98);
		file.WriteIt(SavedValue);
		file.WriteIt(DustTimer);
		return true;
	}
	return false;
}

Reward::~Reward()
{
	Reward* previous = NULL;
	Reward* current = FirstReward;
	while (current != NULL && current != this)
	{
		previous = current;
		current = current->NextReward;
	}
	if (current == this)
	{
		if (previous == NULL)
		{
			FirstReward = NextReward;
		}
		else
		{
			previous->NextReward = NextReward;
		}
	}
}

void Reward::Swap3DObject()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (OpeningMesh == NULL)
	{
		OpeningMesh = LH3DMesh::CreateFromHD("Data\\MISC\\coffre.l3d", false);
	}
	Game3dObject = Game3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(OpeningMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetSpecialLight(true);
	LH3DMaterial& material = Game3dObject->GetMesh()->submeshes[0]->primitives_[7]->Material;
	uint8_t       flags = material.Flags | LH3DMaterial::FLAG_NEED_TILLING;
	material.render_mode = LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ;
	material.Flags = flags;
	if (OpeningAnimation == NULL)
	{
		OpeningAnimation = LH3DAnim::Load("Data\\MISC\\coffre.anm");
	}
	Game3dObject->SetCurrentAnim(OpeningAnimation);
}

Reward::Reward(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, float y_angle, float scale,
               Town* town)
	: MobileObject(coords, info, NULL, y_angle, scale)
{
	NextReward = FirstReward;
	FirstReward = this;
	Alignment = 0.0f;
	AttachedThing = NULL;
	Player = player;
	GGame::g_game->GameLists.rewards.Add(this);
	this->town = town;
	DisappearTimer = REWARD_DISAPPEAR_TIME;
}

void Reward::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if (OpeningAnimation == NULL)
	{
		OpeningAnimation = LH3DAnim::Load("Data\\MISC\\coffre.anm");
	}
	if (ChestMesh == NULL)
	{
		ChestMesh = LH3DMesh::CreateFromHD("Data\\MISC\\chest0.l3d", false);
	}
	if (OpeningMesh == NULL)
	{
		OpeningMesh = LH3DMesh::CreateFromHD("Data\\MISC\\coffre.l3d", false);
	}
	Game3dObject = Game3DObject::Create(LH3DObject::STATIC);
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(ChestMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->SetShadowOnTexture(true);
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		Sprite = LH3DSprite::Create(REWARD_SPRITE_COUNT, true);
		for (int i = 0; i < REWARD_SPRITE_COUNT; i++)
		{
			LH3DSprite* sprite = &Sprite[i];
			float       z = Random(-2.0f, 2.0f);
			float       y = Random(0.0f, 2.0f);
			sprite->pos.x = Random(-2.0f, 2.0f);
			sprite->pos.y = y;
			sprite->pos.z = z;
			const LHPoint& centre = Game3dObject->matrix.GetPos();
			sprite->pos.x = sprite->pos.x + centre.x;
			sprite->pos.y = y + centre.y;
			sprite->pos.z = z + centre.z;
			sprite->material = g_smoke_mat;
			sprite->SetFrameNumber((long)Random(0.0f, 15.0f));
			sprite->SetSize(0.7f);
			float shade = Random(0.25f, 1.0f);
			sprite->colour =
				((int)(RewardColourRed * shade) << 16) | ((int)(shade * 180.0f) << 8) | (int)(shade * 140.0f);
		}
		if (State == REWARD_STATE_COLLECTED)
		{
			Swap3DObject();
		}
		if (ReachedFloor)
		{
			InsertPending = false;
			if (!(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
			{
				InsertMapObject();
			}
		}
	}
}

Reward* Reward::Create(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, bool32_t from_sky,
                       float saved_value, float, Town* town)
{
	Reward* reward = NEW(130) Reward(coords, info, player, 0.0f, 1.0f, NULL);
	if (reward != NULL)
	{
		if (town != NULL)
		{
			reward->town = town;
		}
		reward->CallVirtualFunctionsForCreation(coords);
		reward->Active = false;
		reward->field_0x80 = 0;
		reward->ReachedFloor = from_sky;
		reward->FallTime = 0.0f;
		reward->field_0x98 = -1;
		reward->SavedValue = saved_value;
		reward->InsertPending = false;
		if (from_sky)
		{
			reward->State = REWARD_STATE_FALLING;
			reward->DustTimer = 0;
			reward->Sprite = NULL;
			reward->InsertMapObject();
			GLandscape::DrawListRebuildCount = 1;
		}
		else
		{
			reward->State = REWARD_STATE_ON_GROUND;
			reward->DustTimer = REWARD_DUST_TIME;
		}
	}
	return reward;
}

void Reward::ToBeDeleted(bool32_t delete_now)
{
	if (AttachedThing != NULL)
	{
		AttachedThing->ToBeDeleted(false);
		AttachedThing = NULL;
	}
	if (Sprite != NULL)
	{
		Sprite->Release();
		Sprite = NULL;
	}
	GGame::g_game->GameLists.rewards.Remove(this);
	MobileObject::ToBeDeleted(delete_now);
}

GPlayer* Reward::GetPlayer()
{
	return Player;
}

uint32_t Reward::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (status->GetPlayer() == GetPlayer())
	{
		return State != REWARD_STATE_COLLECTED;
	}
	return false;
}

void Reward::Draw()
{
	ProcessDrawing();
}

float Reward::GetAngleFalling(float time)
{
	if (time <= 0.0f)
	{
		return 0.0f;
	}
	return time * PI_F;
}

void Reward::ProcessReachFloor()
{
	if (!ReachedFloor)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_PLANTSCAFFOLD_01;
		options.Follow = false;
		options.AttachedObject = NULL;
		options.Positional = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
		InsertPending = true;
		ReachedFloor = true;
		State = REWARD_STATE_FALLING;
		LH3DCameraChecker::Create(200.0f, LHPoint(0.0f, 0.0f, 0.0f), 1.0f, 400, false);
	}
}

void Reward::DrawDust()
{
	if (State == REWARD_STATE_FALLING && DustTimer != 0)
	{
		float    time = DustTimer * RewardDustTimeScale;
		uint32_t alpha = (int)(time * 255.0f) << 24;
		for (int i = 0; i < REWARD_SPRITE_COUNT; i++)
		{
			LH3DSprite* sprite = &Sprite[i];
			sprite->colour = (sprite->colour.GetColor() & 0xffffff) | alpha;
			sprite->SetSize((1.0f - time) * 1.8f + 0.7f);
			sprite->AddDrawing();
		}
		DustTimer -= LH3DTech::g_game_time_inc;
		if (DustTimer < 0)
		{
			DustTimer = 0;
		}
	}
}

float Reward::GetAltitutdFalling(float time)
{
	if (time <= 0.0f)
	{
		return REWARD_FALL_ALTITUDE;
	}
	float altitude = REWARD_FALL_ALTITUDE - time * REWARD_FALL_SPEED;
	if (altitude <= 0.0f)
	{
		altitude = 0.0f;
		ProcessReachFloor();
	}
	return altitude;
}

void Reward::DrawAll()
{
	for (Reward* reward = FirstReward; reward != NULL; reward = reward->NextReward)
	{
		if (reward->State == REWARD_STATE_ON_GROUND)
		{
			reward->ProcessDrawing();
		}
	}
}

float Reward::GetWeight()
{
	return RewardWeight;
}

void Reward::ProcessList()
{
	Reward* reward = GGame::g_game->GameLists.rewards.GetHead();
	while (reward != NULL)
	{
		Reward* next = GGame::g_game->GameLists.rewards.FindNext(reward);
		reward->Process();
		reward = next;
	}
}

uint32_t Reward::Process()
{
	if (InsertPending)
	{
		InsertPending = false;
		InsertMapObject();
		if (GLandscape::DrawObjectCount != GLANDSCAPE_MAX_DRAW_OBJECTS - 1 && !InDrawList &&
		    !(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && (Game3dObject == NULL || !Game3dObject->GetDontDraw()))
		{
			GLandscape::DrawObjects[GLandscape::DrawObjectCount] = this;
			InDrawList = true;
			GLandscape::DrawObjectCount++;
		}
	}
	if (State == REWARD_STATE_COLLECTED)
	{
		if (--DisappearTimer <= 0)
		{
			ToBeDeleted(false);
		}
	}
	return 1;
}

bool32_t Reward::CanBecomeAPhysicsObject()
{
	return State == REWARD_STATE_FALLING;
}

bool32_t Reward::IsReward() const
{
	return true;
}

bool32_t Reward::IsActive() const
{
	return Active;
}
