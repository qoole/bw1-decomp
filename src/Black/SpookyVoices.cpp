#include "SpookyVoices.h"

#include <ctype.h>
#include <time.h> /* For time, localtime */

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For CHAR2WCHAR */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h> /* For RegistryRetrieveString */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_SPOOKY_NAMES_01 */

#include "HelpTextSamples.h"
#include "SpookyVoiceInfo.h"

#include "Audio.h"
#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "Global.h"
#include "HelpText.h" /* For HelpTextDataBase */
#include "InterfaceStatus.h"
#include "LHNetBase.h"
#include "PlayerProfile.h"
#include "Rand.h"
#include "SoundGuidance.h"

static const uint32_t SpookyNames[] = {
	HELP_TEXT_SPOOKY_NAMES_01, HELP_TEXT_SPOOKY_NAMES_02, HELP_TEXT_SPOOKY_NAMES_03, HELP_TEXT_SPOOKY_NAMES_04,
	HELP_TEXT_SPOOKY_NAMES_05, HELP_TEXT_SPOOKY_NAMES_06, HELP_TEXT_SPOOKY_NAMES_07, HELP_TEXT_SPOOKY_NAMES_08,
	HELP_TEXT_SPOOKY_NAMES_09, HELP_TEXT_SPOOKY_NAMES_10, HELP_TEXT_SPOOKY_NAMES_11, HELP_TEXT_SPOOKY_NAMES_12,
	HELP_TEXT_SPOOKY_NAMES_13, HELP_TEXT_SPOOKY_NAMES_14, HELP_TEXT_SPOOKY_NAMES_15, HELP_TEXT_SPOOKY_NAMES_16,
	HELP_TEXT_SPOOKY_NAMES_17, HELP_TEXT_SPOOKY_NAMES_18, HELP_TEXT_SPOOKY_NAMES_19, HELP_TEXT_SPOOKY_NAMES_20,
	HELP_TEXT_SPOOKY_NAMES_21, HELP_TEXT_SPOOKY_NAMES_22, HELP_TEXT_SPOOKY_NAMES_23, HELP_TEXT_SPOOKY_NAMES_24,
	HELP_TEXT_SPOOKY_NAMES_25, HELP_TEXT_SPOOKY_NAMES_26, HELP_TEXT_SPOOKY_NAMES_27, HELP_TEXT_SPOOKY_NAMES_28,
	HELP_TEXT_SPOOKY_NAMES_29, HELP_TEXT_SPOOKY_NAMES_30, HELP_TEXT_SPOOKY_NAMES_31, HELP_TEXT_SPOOKY_NAMES_32,
	HELP_TEXT_SPOOKY_NAMES_33, HELP_TEXT_SPOOKY_NAMES_34, HELP_TEXT_SPOOKY_NAMES_35, HELP_TEXT_SPOOKY_NAMES_36,
	HELP_TEXT_SPOOKY_NAMES_37, HELP_TEXT_SPOOKY_NAMES_38, HELP_TEXT_SPOOKY_NAMES_39, HELP_TEXT_SPOOKY_NAMES_40,
	HELP_TEXT_SPOOKY_NAMES_41, HELP_TEXT_SPOOKY_NAMES_42, HELP_TEXT_SPOOKY_NAMES_43, HELP_TEXT_SPOOKY_NAMES_44,
	HELP_TEXT_SPOOKY_NAMES_45, HELP_TEXT_SPOOKY_NAMES_46, HELP_TEXT_SPOOKY_NAMES_47, HELP_TEXT_SPOOKY_NAMES_48,
	HELP_TEXT_SPOOKY_NAMES_49, HELP_TEXT_SPOOKY_NAMES_50, HELP_TEXT_SPOOKY_NAMES_51, HELP_TEXT_SPOOKY_NAMES_52,
	HELP_TEXT_SPOOKY_NAMES_53, HELP_TEXT_SPOOKY_NAMES_54, HELP_TEXT_SPOOKY_NAMES_55, HELP_TEXT_SPOOKY_NAMES_56,
	HELP_TEXT_SPOOKY_NAMES_57, HELP_TEXT_SPOOKY_NAMES_58, HELP_TEXT_SPOOKY_NAMES_59, HELP_TEXT_SPOOKY_NAMES_60,
	HELP_TEXT_SPOOKY_NAMES_61, HELP_TEXT_SPOOKY_NAMES_62, HELP_TEXT_SPOOKY_NAMES_63, HELP_TEXT_SPOOKY_NAMES_64,
	HELP_TEXT_SPOOKY_NAMES_65, HELP_TEXT_SPOOKY_NAMES_66, HELP_TEXT_SPOOKY_NAMES_67, HELP_TEXT_SPOOKY_NAMES_68,
	HELP_TEXT_SPOOKY_NAMES_69, HELP_TEXT_SPOOKY_NAMES_70, HELP_TEXT_SPOOKY_NAMES_71, HELP_TEXT_SPOOKY_NAMES_72,
	HELP_TEXT_SPOOKY_NAMES_73, HELP_TEXT_SPOOKY_NAMES_74, HELP_TEXT_SPOOKY_NAMES_75, HELP_TEXT_SPOOKY_NAMES_76,
	HELP_TEXT_SPOOKY_NAMES_77, HELP_TEXT_SPOOKY_NAMES_78, HELP_TEXT_SPOOKY_NAMES_79, HELP_TEXT_SPOOKY_NAMES_80,
	HELP_TEXT_SPOOKY_NAMES_81, HELP_TEXT_SPOOKY_NAMES_82, HELP_TEXT_SPOOKY_NAMES_83, HELP_TEXT_SPOOKY_NAMES_84,
	HELP_TEXT_SPOOKY_NAMES_85, HELP_TEXT_SPOOKY_NAMES_86, HELP_TEXT_SPOOKY_NAMES_87, HELP_TEXT_SPOOKY_NAMES_88,
	HELP_TEXT_SPOOKY_NAMES_89, HELP_TEXT_SPOOKY_NAMES_90, HELP_TEXT_SPOOKY_NAMES_91, HELP_TEXT_SPOOKY_NAMES_92,
	HELP_TEXT_SPOOKY_NAMES_93, HELP_TEXT_SPOOKY_NAMES_94, HELP_TEXT_SPOOKY_NAMES_95, HELP_TEXT_SPOOKY_NAMES_96,
	HELP_TEXT_SPOOKY_NAMES_97, HELP_TEXT_SPOOKY_NAMES_98, HELP_TEXT_SPOOKY_NAMES_99, HELP_TEXT_SPOOKY_NAMES_100,
};

GSpookyVoices GSpookyVoices::SpookyVoices;

GSpookyVoiceInfo GSpookyVoiceInfo::Infos[NUM_SPOOKY_NAMES];

GSpookyVoices::GSpookyVoices() {}

GSpookyVoices::~GSpookyVoices() {}

void GSpookyVoices::Close()
{
	delete SpookyVoices.PlayOptions;
}

void GSpookyVoices::Init()
{
	SpookyVoices.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
	SpookyVoices.PlayOptions = NEW(41) LH_SamplePlayOptions;
	SpookyVoices.PlayOptions->Bank = SpookyVoices.Bank;
	SpookyVoices.Name = SpookyVoices.GetName();
	SpookyVoices.Count = 0;
	SpookyVoices.Timer = 100;
}

void GSpookyVoices::Process()
{
	if (GGame::g_game->LandNumber == 1 || GGame::g_game->LandNumber == 2)
	{
		return;
	}
	if (SpookyVoices.Name > 0)
	{
		if (SpookyVoices.Timer == 0)
		{
			if (SpookyVoices.RightTime())
			{
				float chance = GRand::LocalFloatRand(1.0f);
				if ((uint32_t)((1.0f - chance * chance * chance) * 1000.0f) < SpookyVoices.Count)
				{
					SpookyVoices.Play();
				}
				else
				{
					GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
					status->guidance->HelpSpritesSayOneOffGuidanceIfNecessary(GGuidance::ONE_OFF_GUIDANCE_TYPE_SPOOKY);
				}
				SpookyVoices.Count++;
			}
			SpookyVoices.Timer = 100;
		}
		SpookyVoices.Timer--;
	}
}

bool32_t GSpookyVoices::RightTime()
{
	time_t now;
	time(&now);
	struct tm* local = localtime(&now);
	int        hour = local->tm_hour;
	if (hour >= 23 || hour <= 5 || (hour >= 20 && local->tm_min >= 45 && hour < 21))
	{
		return true;
	}
	return false;
}

void GSpookyVoices::Play()
{
	float pitch = GRand::LocalFloatRand(0.65f);
	if (GRand::LocalRand(2) == 0)
	{
		pitch = 1.0f / (pitch * pitch * pitch + 1.0f);
	}
	else
	{
		pitch = pitch * pitch * pitch + 1.0f;
	}
	uint32_t pan = GRand::LocalRand(180);
	float    volume = GRand::LocalFloatRand(0.8f);
	if (GRand::LocalRand(2) == 0)
	{
		volume = 1.0f / (volume * volume * volume + 1.0f);
	}
	else
	{
		volume = volume * volume * volume + 1.0f;
	}
	PlayOptions->SampleNumber = SpookyVoices.Name;
	PlayOptions->Pitch = (uint32_t)(pitch * 100.0f);
	PlayOptions->Volume = (uint32_t)((float)PlayOptions->Volume * volume);
	PlayOptions->Pan = pan;
	PlayOptions->Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
	Count = 0;
}

int GSpookyVoices::SoundExCode(wchar_t* text)
{
	if (!isalpha(*text))
	{
		return SOUNDEX_CODE_NONE;
	}
	switch (*text | SOUNDEX_CHARACTER_MASK)
	{
	case L'b':
	case L'f':
	case L'p':
	case L'v':
		return SOUNDEX_CODE_BFPV;
	case L'c':
	case L'g':
	case L'j':
	case L'k':
	case L'q':
	case L's':
	case L'x':
	case L'z':
		return SOUNDEX_CODE_CGJKQSXZ;
	case L'd':
	case L't':
		return SOUNDEX_CODE_DT;
	case L'l':
		return SOUNDEX_CODE_L;
	case L'm':
	case L'n':
		return SOUNDEX_CODE_MN;
	case L'r':
		return SOUNDEX_CODE_R;
	case L'a':
	case L'e':
	case L'i':
	case L'o':
	case L'u':
		return SOUNDEX_CODE_NONE;
	}
	return *text;
}

int GSpookyVoices::GetNextSoundexCode(wchar_t*& text)
{
	int code;
	do
	{
		if (*text == L'\0')
		{
			return SOUNDEX_CODE_NONE;
		}
		if (*text == L' ')
		{
			return SOUNDEX_CODE_NONE;
		}
		code = SoundExCode(text++);
	} while (code == SOUNDEX_CODE_NONE);
	while (SoundExCode(text) == code)
	{
		code++;
	}
	return code;
}

bool GSpookyVoices::PerformSoundexComparison(wchar_t* first, wchar_t* second)
{
	if (*first != *second)
	{
		return false;
	}
	if (*first == L'\0')
	{
		return false;
	}
	first++;
	second++;
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	return true;
}

bool GSpookyVoices::SoundexOverlap(wchar_t* name, wchar_t* words)
{
	while (*words != L'\0')
	{
		if (PerformSoundexComparison(name, words))
		{
			return true;
		}
		while (*words != L'\0' && *words != L' ')
		{
			words++;
		}
		if (*words != L'\0')
		{
			words++;
		}
	}
	return false;
}

uint32_t GSpookyVoices::GetName()
{
	uint32_t sample = 0;
	if (!TrySoundex(PlayerProfile::Profile.CurrentProfile, sample))
	{
		wchar_t* userName = LHNetBase::Instance.User->GetName();
		if (!TrySoundex(userName, sample))
		{
			unsigned long size = 0x200;
			char*         name = NEW(340) char[0x200];
			if (RegistryRetrieveString("Software\\Microsoft\\MS Setup (ACME)\\User Info", "DefName", name, &size) ==
			    LH_OK)
			{
				wchar_t* wideName = CHAR2WCHAR(name);
				TrySoundex(wideName, sample);
			}
		}
	}
	return sample;
}

bool32_t GSpookyVoices::TrySoundex(wchar_t* name, uint32_t& sample)
{
	if (name != NULL && *name != L'\0')
	{
		for (int i = 0; i < 100; i++)
		{
			if (SoundexOverlap(HelpTextDataBase::HelpTextDatabase.GetHelpText(SpookyNames[i]), name))
			{
				sample = HelpTextSamples[SpookyNames[i]].Sample;
				return true;
			}
		}
	}
	return false;
}

void GSpookyVoices::GetPlayerName()
{
	SpookyVoices.Name = SpookyVoices.GetName();
}
