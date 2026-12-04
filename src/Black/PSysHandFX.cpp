#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h> /* For class LH3DGJAnimVolFX */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>    /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>        /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>      /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>        /* For LH3DTech::g_camera_to_world */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For class LH_SamplePlayOptions */
#include <chlasm/AllMeshes.h>                             /* For MSH_CREED */
#include <chlasm/LHSample.h>                              /* For LH_SAMPLE_G_SPELLPOWERUPBAND */
#include <chlasm/SoundAction.h>                           /* For enum LHSoundAction */

#include "Audio.h"
#include "ControlHand.h"
#include "Creature3D.h"
#include "Game.h"
#include "GameTimeConstants.h"
#include "Global.h"
#include "GJUtils.h"
#include "Interface.h"
#include "HelpText.h"
#include "HelpTextDataBase.h"
#include "PSysHandFX.h"
#include "PowerSpin.h"

HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* hand_fx = NEW(147) PHandFX();
	hand_fx->LoadMesh();
	return (HandFX*)hand_fx;
}

float PSysHandFX::GetPUPulseDuration()
{
	return 2.4f;
}

float PSysHandFX::GetPUPulseDelay()
{
	return 2.1f;
}

static wchar_t* GetTribalPowerText(TRIBE_TYPE type)
{
	if (type > TRIBE_TYPE_NONE && type < TRIBE_TYPE_LAST)
	{
		return HelpTextData::GetTextL(HELP_TEXT_TRIBEPOWER_01 + type);
	}
	return NULL;
}

void PSysHandFX::CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& pos, unsigned long colour)
{
	PowerSpinRunner::Create(GetTribalPowerText(type), pos, LH3DColor(colour), false);
}

PHandFX::Band::Band(LH3DMesh* mesh, long index, float start_delay, bool permanent, float duration, uint8_t start_alpha,
                    uint8_t end_alpha, bool fade_out, unsigned long start_colour, unsigned long end_colour)
	: Previous(NULL), Next(NULL), Object(NULL), Angle(0.0f), Age(0.0f), StartDelay(start_delay), Duration(duration),
	  StartAlpha(start_alpha), EndAlpha(end_alpha), StartColour(start_colour), EndColour(end_colour),
	  Permanent(permanent), Index(index), Finished(false), Active(false), FadeOut(fade_out)
{
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(mesh, NULL, NULL);
}

PHandFX::Band::~Band()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
}

PHandFX::PHandFX()
	: Mesh(NULL), TribalPowerRing(NULL), BandRadius(10.0f), BandHeight(100.0f), BandThickness(12.0f),
	  BandRadiusStep(10.0f), BandHeightStep(40.0f), ChargeEndAlphaMin(15), ChargeStartAlphaMin(3),
	  ChargeEndAlphaMax(50), ChargeStartAlphaMax(5), ChargeDurationMin(3.5f), ChargeDurationMax(1.0f),
	  ChargeIntervalMax(6.0f), ChargeIntervalMin(0.3f), TempEndAlpha(120), TempStartAlpha(20), PermEndAlpha(130),
	  PermStartAlpha(20), BandDuration(0.85f), ChargeTime(0.0f), WasCharging(false), Charging(false)
{
	Texture = NULL;
	Material = NULL;
	ChargeLevel = 0.0f;
	ChargeRate = 0.0f;
	ChargeBandCount = 32;
	ChargeFloor = -20.0f;
	PermBandSpacing = 4.0f;
	PermBandFade = 0.5f;
}

PHandFX::~PHandFX()
{
	if (Mesh != NULL)
	{
		Mesh = NULL;
	}
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
	while (Bands.First != NULL)
	{
		Bands.DeleteFromList(Bands.First);
	}
}

void PHandFX::Release()
{
	delete this;
}

void PHandFX::LoadMesh()
{
	if (Mesh == NULL)
	{
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.cull = true;
		props.AlphaBlend = false;
		Mesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
	}
}

uint32_t PHandFX::GetPULevel()
{
	return PermBands.Count;
}

void PHandFX::AddPermBand(float start_delay)
{
	PermBands.InsertIntoList(NEW(269) Band(Mesh, PermBands.GetCount() + 1, start_delay, true, BandDuration,
	                                       PermStartAlpha, PermEndAlpha, false, 0, 0));
}

void PHandFX::AddTempBand(float start_delay)
{
	Bands.InsertIntoList(NEW(274) Band(Mesh, Bands.GetCount(), start_delay, false, BandDuration, TempStartAlpha,
	                                   TempEndAlpha, false, 0, 0));
}

void PHandFX::AddChargeBand(float charge)
{
	float duration = ChargeDurationMin + (ChargeDurationMax - ChargeDurationMin) * charge;
	float startAlphaMax = ChargeStartAlphaMax;
	float startAlphaMin = ChargeStartAlphaMin;
	float endAlphaMax = ChargeEndAlphaMax;
	float endAlphaMin = ChargeEndAlphaMin;
	Bands.InsertIntoList(NEW(283) Band(Mesh, Bands.GetCount(), 0.0f, false, duration,
	                                   (uint8_t)(startAlphaMin + (startAlphaMax - startAlphaMin) * charge),
	                                   (uint8_t)(endAlphaMin + (endAlphaMax - endAlphaMin) * charge), false, 0, 0));
}

void PHandFX::DoRemoveFromHandVisual()
{
	uint8_t              startAlpha = ChargeStartAlphaMax;
	float                duration = ChargeDurationMax;
	uint8_t              endAlpha = ChargeEndAlphaMax;
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_SHAKEHAND_01;
	options.AttachedObject = (Base*)this;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	Bands.InsertIntoList(NEW(304)
	                         Band(Mesh, Bands.GetCount(), 0.0f, false, duration, startAlpha, endAlpha, true, 0, 0));
}

void PHandFX::RemovePermBand()
{
	if (PermBands.Count != 0)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

void PHandFX::RemoveAllPermBands()
{
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

void PHandFX::DrawHandFX()
{
	float time;
	if (GGame::g_game->Paused)
	{
		time = 0.0f;
	}
	else
	{
		time = (int)LH3DTech::g_game_time_inc * 0.001f;
	}
	Draw(time);
}

void PHandFX::SetPULevel(int level, bool pulse)
{
	int change = level - GetPULevel();
	if (change > 0)
	{
		for (int i = 0; i < change; i++)
		{
			if (PermBands.Count == 5)
			{
				break;
			}
			float delay;
			if (pulse)
			{
				delay = GetPUPulseDuration();
			}
			else
			{
				delay = 0.0f;
			}
			AddPermBand(delay);
		}
	}
	else if (change < 0)
	{
		for (int i = 0; i < -change; i++)
		{
			if (PermBands.Count == 0)
			{
				break;
			}
			RemovePermBand();
		}
	}
}

void PHandFX::AddSpellToHandVisuals(bool pulse)
{
	float delay;
	if (pulse)
	{
		delay = GetPUPulseDuration();
	}
	else
	{
		delay = 0.0f;
	}
	for (int i = 1; i < 5; i++)
	{
		AddTempBand(i * 0.1f + delay);
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLPOWERUPBAND, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
	                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

void PHandFX::StartTribalPowerRing(TRIBE_TYPE tribe)
{
	StopTribalPowerRing();
	LHPoint   pos = LH3DTech::g_camera_to_world.GetPos();
	LH3DColor colour = GGame::g_game->players[GGame::g_game->PlayerIndex].GetPlayerColour() | 0xff000000;
	TribalPowerRing = PowerSpinRunner::Create(GetTribalPowerText(tribe), pos, colour, true);
}

void PHandFX::StopTribalPowerRing()
{
	if (TribalPowerRing != NULL)
	{
		delete TribalPowerRing;
		TribalPowerRing = NULL;
	}
}

void PHandFX::ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe)
{
	LHPoint pos = GGame::g_game->MyInterface()->hand.Get()->GetPos();
	if (TribalPowerRing != NULL)
	{
		TribalPowerRing->FollowHand = false;
		TribalPowerRing->Time = 0.0f;
		TribalPowerRing->StartPos = pos;
		TribalPowerRing = NULL;
	}
	else
	{
		PSysHandFX::CreateTribalPowerColumn(tribe, pos,
		                                    GGame::g_game->players[GGame::g_game->PlayerIndex].GetPlayerColour());
	}
}

HandGlow::~HandGlow()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
	if (VolFX != NULL)
	{
		VolFX->Release();
		VolFX = NULL;
	}
}

void HandGlow::SetPower(float power)
{
	Power = power;
}

void HandGlow::SetScale(float scale)
{
	Scale = scale;
}

float HandGlow::GetPower()
{
	return Power;
}

float HandGlow::GetScale()
{
	return Scale;
}

HandGlows* HandGlows::Create()
{
	return NEW(925) HandGlows();
}

void HandGlows::Release()
{
	delete this;
}

void HandGlows::StopAll()
{
	for (int glow = 0; glow < HAND_GLOW_COUNT; glow++)
	{
		if (Glows[glow] != NULL)
		{
			delete Glows[glow];
			Glows[glow] = NULL;
		}
	}
}

void HandGlows::Stop(HAND_GLOW_TYPE type)
{
	if (Glows[type] != NULL)
	{
		delete Glows[type];
		Glows[type] = NULL;
	}
}

void HandGlows::Start(HAND_GLOW_TYPE type)
{
	if (Glows[type] == NULL)
	{
		Glows[type] = HandGlow::Create();
	}
}

void HandGlows::SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	if (power <= 0.0f)
	{
		Stop(type);
		return;
	}
	if (Glows[type] == NULL)
	{
		Start(type);
	}
	Glows[type]->SetPower(power);
	Glows[type]->SetScale(scale);
}

void HandGlows::GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	if (type >= 0 && type < HAND_GLOW_TYPE_LAST && Glows[type] != NULL)
	{
		*scale = Glows[type]->GetScale();
		*power = Glows[type]->GetPower();
	}
	else
	{
		*power = 0.0f;
		*scale = 0.0f;
	}
}

bool HandGlows::IsAnyActive()
{
	for (int glow = 0; glow < HAND_GLOW_COUNT; glow++)
	{
		if (Glows[glow] != NULL && Glows[glow]->GetPower() > 0.0f)
		{
			return true;
		}
	}
	return false;
}

void LH3DCreature::UpdateHandGlows(LHSoundAction action)
{
	HAND_GLOW_TYPE type = HAND_GLOW_TYPE_0;
	switch (action)
	{
	case SOUND_ACTION_CREED_GLOW_LEFT_0:
	case SOUND_ACTION_CREED_GLOW_LEFT_25:
	case SOUND_ACTION_CREED_GLOW_LEFT_50:
	case SOUND_ACTION_CREED_GLOW_LEFT_75:
	case SOUND_ACTION_CREED_GLOW_LEFT_100:
		type = HAND_GLOW_TYPE_0;
		break;
	case SOUND_ACTION_CREED_GLOW_RIGHT_0:
	case SOUND_ACTION_CREED_GLOW_RIGHT_25:
	case SOUND_ACTION_CREED_GLOW_RIGHT_50:
	case SOUND_ACTION_CREED_GLOW_RIGHT_75:
	case SOUND_ACTION_CREED_GLOW_RIGHT_100:
		type = HAND_GLOW_TYPE_2;
		break;
	case SOUND_ACTION_CREED_GLOW_CENTRE_0:
	case SOUND_ACTION_CREED_GLOW_CENTRE_25:
	case SOUND_ACTION_CREED_GLOW_CENTRE_50:
	case SOUND_ACTION_CREED_GLOW_CENTRE_75:
	case SOUND_ACTION_CREED_GLOW_CENTRE_100:
		type = HAND_GLOW_TYPE_1;
		break;
	}
	float scale = 0.0f;
	switch (action)
	{
	case SOUND_ACTION_CREED_GLOW_LEFT_0:
	case SOUND_ACTION_CREED_GLOW_RIGHT_0:
	case SOUND_ACTION_CREED_GLOW_CENTRE_0:
		scale = 0.0f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_25:
	case SOUND_ACTION_CREED_GLOW_RIGHT_25:
	case SOUND_ACTION_CREED_GLOW_CENTRE_25:
		scale = 0.25f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_50:
	case SOUND_ACTION_CREED_GLOW_RIGHT_50:
	case SOUND_ACTION_CREED_GLOW_CENTRE_50:
		scale = 0.5f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_75:
	case SOUND_ACTION_CREED_GLOW_RIGHT_75:
	case SOUND_ACTION_CREED_GLOW_CENTRE_75:
		scale = 0.75f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_100:
	case SOUND_ACTION_CREED_GLOW_RIGHT_100:
	case SOUND_ACTION_CREED_GLOW_CENTRE_100:
		scale = 1.0f;
		break;
	}
	if (Glows == NULL)
	{
		Glows = HandGlows::Create();
	}
	if (scale <= 0.0f)
	{
		Glows->Stop(type);
		return;
	}
	Glows->Start(type);
	Glows->SetScalePowerTime(type, 1.0f, scale * 2.0f, 1.0f);
}
