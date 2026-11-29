#include "GameTimeConstants.h"
#include "PSysSound.h"
#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Global.h"
#include "PSysAtomCore.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>

#define PSYS_SOUND_STOP      1
#define PSYS_SOUND_SOFT_STOP 2

const float PSysSoundMaxDistance = 1200.0f;

class PSysSounds
{
public:
	LHLinkedList<PSysSound*> List;

	// BW1W120 006d10c0 BW1M119 inlined
	PSysSounds();
	// BW1W120 006d10d0 BW1M119 0148f1f0
	~PSysSounds();

	// BW1W120 006d10e0 BW1M119 inlined
	void Add(PSysSound* sound);
	// BW1W120 006d1110 BW1M119 inlined
	void Remove(PSysSound* sound);
	// BW1W120 006d1160 BW1M119 inlined
	void DeleteAll();
	// BW1W120 006d1190 BW1M119 inlined
	void OnClearMap();
	// BW1W120 006d11a0 BW1M119 0108fa30
	void Process();
};

static float unused = 0.0f;
long         PSysSound::Count = 0;

static PSysSounds Sounds;

void PSysSoundsInterface::Process()
{
	Sounds.Process();
}

void PSysSoundsInterface::OnClearMap()
{
	Sounds.OnClearMap();
}

void PSysSound::Init()
{
	RepeatTime = 0.0f;
	Count++;
	Sounds.Add(this);
}

PSysSound::PSysSound() : Previous(NULL), Next(NULL)
{
	Init();
}

PSysSound::PSysSound(AtomCore* core, const PSysSoundAction& action)
	: Previous(NULL), Next(NULL), Action(action), Stopped(false)
{
	Init();
	Core = core;
}

PSysSound::~PSysSound()
{
	Count--;
	Sounds.Remove(this);
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}

bool32_t PSysSound::Get3DSoundPos(LHPoint* pos)
{
	if (Core != NULL)
	{
		pos->Set(Core->LastDrawPosInfo.Transform.GetPos());
		if (Action.UseGroundHeight)
		{
			pos->y = LH3DIsland::GetAltitude(*pos);
		}
	}
	return true;
}

bool PSysSound::IsActive() const
{
	if (Action.Looping && Core != NULL)
	{
		return true;
	}
	if (GGlobal::Global.audio->IsSamplePlaying((Base*)this, AUDIO_SFX_BANK_TYPE_SPELL))
	{
		return true;
	}
	return false;
}

PSysSounds::PSysSounds() {}

PSysSounds::~PSysSounds()
{
	DeleteAll();
}

void PSysSounds::Add(PSysSound* sound)
{
	List.Add(sound);
}

void PSysSounds::Remove(PSysSound* sound)
{
	List.Remove(sound);
}

void PSysSounds::DeleteAll()
{
	LHLinkedNode<PSysSound*>* node;
	while ((node = List.GetStart()) != NULL)
	{
		node->payload->Core = NULL;
		delete node->payload;
	}
}

void PSysSounds::OnClearMap()
{
	DeleteAll();
}

void PSysSounds::Process()
{
	LH_AudioSystem*           audioSystem = GGlobal::Global.audio->AudioSystem;
	float                     timeStep = GameInfo.MillisecondsPerGameTurn * 0.001f;
	LHLinkedNode<PSysSound*>* next;
	for (LHLinkedNode<PSysSound*>* node = List.GetStart(); node != NULL; node = next)
	{
		PSysSound* sound = node->payload;
		next = node->next.Get();
		if (sound->Core == NULL)
		{
			LH_SampleInfo* info = NULL;
			audioSystem->LHSampleIsPlaying(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL),
			                               (unsigned long)sound, &info);
			if (info != NULL)
			{
				if (sound->Action.Volume != 0)
				{
					long volume = info->Volume - sound->Action.Volume;
					audioSystem->LHSampleSetVolume(info, volume < 0 ? 0 : volume);
				}
				if (!sound->Stopped)
				{
					long key[SOUND_KEY_LENGTH];
					key[0] = sound->Action.Level;
					key[1] = sound->Action.field_0xc;
					key[2] = 1;
					key[3] = sound->Action.field_0x4;
					key[4] = sound->Action.Action;
					GGlobal::Global.audio->SamplePlayAnimEffect(
						sound, 0.0f, key, sound->Action.SoftRelease ? PSYS_SOUND_SOFT_STOP : PSYS_SOUND_STOP,
						GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f, 0.0f);
					sound->Stopped = true;
				}
			}
			else
			{
				next = node->next.Get();
				delete sound;
			}
		}
		else if (sound->Action.Looping ||
		         (sound->Action.Flag1 && sound->RepeatTime > 0.0f && (sound->RepeatTime -= timeStep) < 0.0f))
		{
			LHPoint pos;
			sound->Get3DSoundPos(&pos);
			float distanceSq = GGame::g_game->GetCamera()->GetDistanceSq(pos);
			if (distanceSq < PSysSoundMaxDistance * PSysSoundMaxDistance)
			{
				long key[SOUND_KEY_LENGTH];
				key[0] = sound->Action.Level;
				key[1] = sound->Action.field_0xc;
				key[2] = 1;
				key[3] = sound->Action.field_0x4;
				key[4] = sound->Action.Action;
				GGlobal::Global.audio->SamplePlayAnimEffect(sound, (float)sqrt(distanceSq), key, 0,
				                                            GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL),
				                                            true, 0.0f, 0.0f);
			}
		}
	}
}

bool32_t PSysSound::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		LoadIt(file, Count);
		LoadSafe(file, Action);
		LoadIt(file, RepeatTime);
		LoadSafe(file, (PSysBase*&)Core);
		LoadIt(file, Stopped);
		return true;
	}
	return false;
}

bool32_t PSysSound::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		SaveIt(file, Count);
		SaveSafe(file, Action);
		SaveIt(file, RepeatTime);
		SaveSafe(file, (PSysBase*&)Core);
		SaveIt(file, Stopped);
		return true;
	}
	return false;
}
