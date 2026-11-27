static float unused;

#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "VirtualInfluence.h"

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/AudioSFX.h> /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/LHSample.h> /* For enum LH_SAMPLE */

#include "Audio.h"
#include "Citadel.h"
#include "CitadelInfo.h"
#include "ControlHand.h"
#include "GJUtils.h"
#include "Game.h"
#include "Global.h"
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "PSysGlobal.h"
#include "Player.h"
#include "Utils.h"
#include "WorshipSite.h"

class fn_class
{
public:
	fn_class(GVirtualInfluence* influence) : Influence(influence) {}

	bool operator()(const MapCoords& pos) const
	{
		return !Influence::IsInAntiInfluence(pos, Influence->GetInterfaceStatus()->GetPlayer()) &&
		       Influence::IsInPlayerRawInfluence(pos, Influence->GetInterfaceStatus()->GetPlayer());
	}

	GVirtualInfluence* Influence;
};

GVirtualInfluence::GVirtualInfluence(GInterfaceStatus* status)
{
	InterfaceStatus = status;
	Radius = 10.0f;
	Disabled = false;
	SoundFraction = Strength = 1.0f;
	InfluencePos.Clear();
	EdgePos.Clear();
	SoundPlaying = false;
}

GVirtualInfluence::~GVirtualInfluence() {}

void GVirtualInfluence::Process()
{
	if (Disabled)
	{
		return;
	}
	const MapCoords& pos = InterfaceStatus->GetHandCollide();
	HandPos = pos;
	LastHandPos = pos;
	if (Influence::IsInAntiInfluence(HandPos, InterfaceStatus->GetPlayer()))
	{
		Strength = 0.0f;
		return;
	}
	if (Influence::IsInPlayerRawInfluence(HandPos, InterfaceStatus->GetPlayer()))
	{
		InfluencePos = HandPos;
		EdgePos.Clear();
		float strength = Strength + 0.1f;
		LastInfluenceTurn = GGame::g_game->data.GameTurn;
		Strength = strength < 1.0f ? strength : 1.0f;
		return;
	}
	float distance = InfluencePos.GetDistance(HandPos);
	float turns = (float)(GGame::g_game->data.GameTurn - LastInfluenceTurn);
	float timeScale = 1.0f / (TakeChants() / GetChantsForHalfTime() + 1.0f);
	float distanceModifier = GUtils::GetDistanceModifier(distance, GetMaximumDistance());
	float timeModifier = GUtils::GetDistanceModifier(turns * timeScale, GetMaximumTime());
	TimeScale = timeScale;
	Strength -= 1.0f - timeModifier * distanceModifier;
	if (Strength < 0.1f)
	{
		Strength = 0.0f;
	}
}

void GVirtualInfluence::StartSound(float fraction)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_VIRTUALINFLUENCE_04;
	options.AttachedObject = InterfaceStatus->GetPlayer();
	options.Positional = false;
	options.Follow = false;
	options.PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	options.Pitch = (uint32_t)(fraction * 100.0f);
	GGlobal::Global.audio->PlaySoundEffect(&options);
	SoundPlaying = true;
}

void GVirtualInfluence::StopSound()
{
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                              (uint32_t)InterfaceStatus->GetPlayer(), AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundPlaying = false;
}

void GVirtualInfluence::SetSoundFraction(float fraction)
{
	if (!GGlobal::Global.audio->IsSamplePlaying((unsigned long)InterfaceStatus->GetPlayer(),
	                                            LH_SAMPLE_G_VIRTUALINFLUENCE_04, AUDIO_SFX_BANK_TYPE_IN_GAME))
	{
		StartSound(fraction);
	}
	LH_AudioBank* bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	GGlobal::Global.audio->SampleSetPitch(bank, (unsigned long)InterfaceStatus->GetPlayer(),
	                                      LH_SAMPLE_G_VIRTUALINFLUENCE_04, (unsigned long)(fraction * 100.0f));
}

void GVirtualInfluence::Draw()
{
	GInterface* myInterface = GGame::g_game->MyInterface();
	if (GetInterfaceStatus() != myInterface->GetStatus())
	{
		return;
	}
	MapCoords      handPos;
	const LHPoint& point = GetInterfaceStatus()->GetInterface()->GetRenderHand()->position;
	handPos.SetX(point.x);
	handPos.SetZ(point.z);
	handPos.altitude = 0.0f;
	fn_class fn(this);
	if (Strength != 0.0f && InfluencePos.x != 0 && !Disabled && fn(InfluencePos) &&
	    !Influence::IsInAntiInfluence(handPos, GetInterfaceStatus()->GetPlayer()) &&
	    !Influence::IsInPlayerRawInfluence(handPos, GetInterfaceStatus()->GetPlayer()))
	{
		float fraction = GetClampedStrength();
		if (!SoundPlaying)
		{
			StartSound(SoundFraction = Strength);
		}
		if (EdgePos.x == 0)
		{
			GJUtils::FindByBisection(fn, handPos, InfluencePos, 4, &EdgePos);
		}
		PSysGlobal::AddManaPathSprite(EdgePos, handPos, InterfaceStatus->GetPlayer()->GetPlayer3DColor(), fraction);
		SetSoundFraction(GetClampedSoundFraction());
		return;
	}
	if (SoundPlaying)
	{
		StopSound();
	}
}

bool32_t GVirtualInfluence::IsActive()
{
	return Strength > 0.0f && !Disabled;
}

float GVirtualInfluence::GetChantsForHalfTime()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceChantsForHalfTime;
}

float GVirtualInfluence::GetMaximumDistance()
{
	return InterfaceStatus->GetPlayer()->InfluencePower / 5.0f +
	       GCitadelInfo::GetInfo()->VirtualInfluenceMaximumDistance;
}

float GVirtualInfluence::GetMaximumTime()
{
	float power = InterfaceStatus->GetPlayer()->InfluencePower;
	power /= 5.0f;
	return power + GCitadelInfo::GetInfo()->VirtualInfluenceMaximumTime;
}

float GVirtualInfluence::TakeChants()
{
	Citadel* citadel = InterfaceStatus->GetPlayer()->GetCitadel();
	float    total = 0.0f;
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				float chants = site->GetChantsAvailableForVirtualInfluence();
				site->UseChants(chants);
				total += chants;
			}
		}
	}
	return total;
}

float GVirtualInfluence::GetStrength()
{
	return GetClampedStrength();
}

float GVirtualInfluence::GetInterfaceStatusInfluence(const MapCoords& pos, INFL_CALC_TYPE type)
{
	if (!Influence::IsInAntiInfluence(pos, InterfaceStatus->GetPlayer()))
	{
		MapCoords handPos = InterfaceStatus->GetHandCollide();
		MapCoords testPos = pos;
		if ((type == INFL_CALC_TYPE_DEFAULT && !GGame::g_game->field_0x59a4) ||
		    type == INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND)
		{
			if (InterfaceStatus == GGame::g_game->MyInterfaceStatus())
			{
				testPos += handPos - InterfaceStatus->GetInterface()->Collide.pos;
			}
		}
		float distance = handPos.GetDistance(testPos);
		if (GetRadius() > distance)
		{
			return GetStrength();
		}
	}
	return 0.0f;
}

float GVirtualInfluence::GetRadius()
{
	return GetStrength() * Radius;
}
