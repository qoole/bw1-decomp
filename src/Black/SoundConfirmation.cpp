#include <math.h> /* For fabs */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "HelpTextSamples.h"

#include "Audio.h"
#include "Game.h"
#include "Global.h"
#include "Rand.h"
#include "SoundConfirmation.h"

const uint32_t GConfirmation::MinTurnsBetweenSamples = 20;

GConfirmation::GConfirmation() {}

GConfirmation::~GConfirmation() {}

GConfirmation GConfirmation::Confirmation;

void GConfirmation::Init()
{
	Confirmation.PlayOptions = NEW(31) LH_SamplePlayOptions;
	Confirmation.PlayOptions->Volume = 100;
	Confirmation.PlayOptions->Pan = 90;
	Confirmation.PlayOptions->AttachedObject = NULL;
	Confirmation.Active = false;
	Confirmation.PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_HELP_SPRITES);
	Confirmation.PlayOptions->Positional = false;
	Confirmation.PlayOptions->Follow = false;
	Confirmation.LastPlayTime = 0;
	Confirmation.Value = NULL;
	Confirmation.LastSlowdownTime = 0;
}

void GConfirmation::Close()
{
	delete Confirmation.PlayOptions;
}

void GConfirmation::Start(float* value, float range, int unused)
{
	Confirmation.Value = value;
	Confirmation.Range = range;
	Confirmation.Active = true;
	Confirmation.LastPlayTime = 0;
	Confirmation.LastSlowdownTime = 0;
}

void GConfirmation::Stop()
{
	Confirmation.Active = false;
}

void GConfirmation::Process()
{
	if (!Confirmation.Active)
	{
		return;
	}
	float value = *Confirmation.Value / Confirmation.Range;
	if (value < -1.0f)
	{
		value = -1.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	value = fabs(value);
	if (value == 1.0f)
	{
		if (GGame::g_game->data.GameTurn - Confirmation.LastSlowdownTime > 100)
		{
			Confirmation.PlaySlowdown();
			Confirmation.LastSlowdownTime = GGame::g_game->data.GameTurn;
		}
	}
	else if (value > 0.0f)
	{
		Confirmation.PlayYes(value);
	}
	else if (value < 0.0f)
	{
		Confirmation.PlayNo(value);
	}
}

bool32_t GConfirmation::PlayYes(float value)
{
	if (IsReadyToPlay(value))
	{
		uint32_t range =
			HelpTextSamples[HELP_TEXT_ROTATION_YES_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(range) + HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTime = GGame::g_game->data.GameTurn;
		return true;
	}
	return false;
}

bool32_t GConfirmation::PlayBetter(float value)
{
	if (IsReadyToPlay(value))
	{
		uint32_t range =
			HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample - HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(range) + HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTime = GGame::g_game->data.GameTurn;
		return true;
	}
	return false;
}

bool32_t GConfirmation::PlayNo(float value)
{
	if (IsReadyToPlay(value))
	{
		uint32_t range =
			HelpTextSamples[HELP_TEXT_ROTATION_NO_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(range) + HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTime = GGame::g_game->data.GameTurn;
		return true;
	}
	return false;
}

bool32_t GConfirmation::PlaySlowdown()
{
	PlayOptions->SampleNumber = HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample;
	GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
	LastPlayTime = GGame::g_game->data.GameTurn;
	return true;
}

bool32_t GConfirmation::PlayDone()
{
	if (IsReadyToPlay(1.0f))
	{
		uint32_t range =
			HelpTextSamples[HELP_TEXT_ROTATION_DONE_02].Sample - HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(range) + HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTime = GGame::g_game->data.GameTurn;
		return true;
	}
	return false;
}

bool32_t GConfirmation::IsReadyToPlay(float value)
{
	if (GGame::g_game->data.GameTurn - Confirmation.LastPlayTime > MinTurnsBetweenSamples)
	{
		float random = GRand::LocalFloatRand(1.0f);
		if (random < fabs(value))
		{
			return true;
		}
	}
	return false;
}
