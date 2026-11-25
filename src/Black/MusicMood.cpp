#include <limits.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include <mmsystem.h>
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "MusicMoodCallbacks.h"
#include "MusicMoodController.h"
#include "MusicMood.h"
#include "Serialise.h"

extern const float MusicMoodBlend = 0.7f;

struct RedbookDisc
{
	unsigned int ID;
	RedbookDisc() { ID = REDBOOK_NO_DISC; }
};

static unsigned long RedbookIDKeys[4] = {0xB16EADE1, 0x471F295A, 0x38BCA4D5, 0xE41926FC};

static RedbookDisc   CurrentDisc;
static unsigned long CurrentMusicID;
static unsigned int  CurrentTrack;
static MusicMood*    CurrentMood;
static float         UpdateTimer;
static MusicMood*    FirstMood;
static MusicEmotion  NullEmotion;

void(__stdcall* MusicMoodCallbacks::SendPacket)(MusicMoodPacket packet);
void(__stdcall* MusicMoodCallbacks::UpdateEmotion)(MusicEmotion& emotion);
static double unused;

bool redbook_status(unsigned int device_id)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_MODE;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
		switch (status.dwReturn)
		{
		case MCI_MODE_STOP:
			return false;
		case MCI_MODE_PLAY:
			return true;
		}
	}
	return false;
}

unsigned int redbook_gettrack(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_CURRENT_TRACK;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

bool redbook_play(unsigned int device_id, int track)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_POSITION;
		status.dwTrack = track;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
		MCI_PLAY_PARMS play;
		play.dwFrom = status.dwReturn;
		play.dwTo = MUSIC_MOOD_CD_PLAY_TO_POSITION;
		mciSendCommand(device_id, MCI_PLAY, MCI_FROM, (DWORD)&play);
		return true;
	}
	return false;
}

bool redbook_stop(unsigned int device_id)
{
	if (device_id != 0)
		mciSendCommand(device_id, MCI_STOP, 0, 0);
	return true;
}

unsigned int redbook_numtracks(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

unsigned int redbook_gettrackinfo(unsigned int device_id, int track, unsigned int* start, unsigned int* end)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_POSITION;
	status.dwTrack = track;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
	unsigned int position = status.dwReturn;
	if (start != NULL)
		*start = position;
	status.dwItem = MCI_STATUS_LENGTH;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
	unsigned int length = status.dwReturn;
	if (end != NULL)
		*end = position + length;
	return length;
}

unsigned long redbook_getid(unsigned int device_id)
{
	unsigned int  numTracks = redbook_numtracks(device_id);
	unsigned long id = 0;
	int           key = 0;
	id ^= RedbookIDKeys[++key & 3] ^ numTracks;
	id = (id << 8) | (id >> 24);
	for (unsigned int track = 0; track < numTracks; track++)
	{
		unsigned int start;
		unsigned int end;
		redbook_gettrackinfo(device_id, track + 1, &start, &end);
		id ^= RedbookIDKeys[++key & 3] ^ start;
		id = (id << 8) | (id >> 24);
		id ^= RedbookIDKeys[++key & 3] ^ end;
		id = (id << 8) | (id >> 24);
	}
	return id;
}

void MusicMood::SetNumTracks(int num_tracks)
{
	if (num_tracks != NumTracks)
	{
		MusicEmotion* emotions = NULL;
		if (num_tracks != 0)
		{
#ifdef VERSION_BW1W100
			emotions = NEW(150) MusicEmotion[num_tracks];
#else
			emotions = NEW(154) MusicEmotion[num_tracks];
#endif
			if (emotions != NULL)
			{
				if (Emotions != NULL)
					memcpy(emotions, Emotions, min(num_tracks, NumTracks) * sizeof(MusicEmotion));
			}
		}
		delete[] Emotions;
		Emotions = emotions;
		NumTracks = num_tracks;
	}
}

MusicMood::~MusicMood()
{
	delete[] Emotions;
}

MusicMood::MusicMood()
{
	Emotions = NULL;
	NumTracks = 0;
	MusicID = 0;
	LastPlayed = 0;
}

void MusicMoodController::SetNullMood()
{
	if (CurrentMood != NULL)
	{
		UpdateCallback();
		CurrentMood = NULL;
		CurrentTrack = 0;
		CurrentMusicID = 0;
		SendPacket();
	}
}

void MusicMoodController::SendPacket()
{
	MusicMoodPacket packet;
	packet.MusicID = CurrentMusicID;
	packet.Track = CurrentTrack;
	packet.NumTracks = CurrentMood != NULL ? CurrentMood->NumTracks : 0;
	packet.Emotion = GetCurrentMusicEmotion() != NULL ? *GetCurrentMusicEmotion() : NullEmotion;
	if (MusicMoodCallbacks::SendPacket != NULL)
		MusicMoodCallbacks::SendPacket(packet);
}

void MusicMoodController::UpdateCallback()
{
	if (CurrentMood != NULL && MusicMoodCallbacks::UpdateEmotion != NULL && GetCurrentMusicEmotion() != NULL)
		MusicMoodCallbacks::UpdateEmotion(*GetCurrentMusicEmotion());
}

void MusicMoodController::UpdateOnGameTurn(float delta_time, bool reset)
{
	UpdateTimer = (reset ? -0.1f : UpdateTimer) - delta_time;
	if (UpdateTimer < 0.0f)
	{
		UpdateTimer = MUSIC_MOOD_IDLE_UPDATE_TIME;
		if (FrontEnd::GatheringDialog->MusicMoodActive())
		{
			UpdateTimer = MUSIC_MOOD_UPDATE_TIME;
			unsigned long musicID = FrontEnd::GatheringDialog->GetMusicID();
			if (musicID != 0)
			{
				if (musicID != CurrentMusicID || CurrentTrack != 1 || CurrentMood == NULL ||
				    CurrentMood->NumTracks != 1)
				{
					UpdateCallback();
					CurrentMusicID = musicID;
					CurrentTrack = 1;
					for (CurrentMood = FirstMood; CurrentMood != NULL; CurrentMood = CurrentMood->Next)
					{
						if (CurrentMood->MusicID == musicID)
							break;
					}
					if (CurrentMood == NULL)
					{
						CurrentMood = GetNewMood();
						CurrentMood->MusicID = CurrentMusicID;
					}
					CurrentMood->SetNumTracks(1);
					time((time_t*)&CurrentMood->LastPlayed);
					SendPacket();
				}
			}
			else
			{
				UpdateTimer = MUSIC_MOOD_NO_MUSIC_UPDATE_TIME;
				SetNullMood();
			}
		}
		else
		{
			UpdateTimer = MUSIC_MOOD_IDLE_UPDATE_TIME;
			SetNullMood();
		}
	}
}

void MusicMoodController::Init()
{
	ReadDatabase(NULL, false);
	CleanMem();
}

void MusicMoodController::Close()
{
	CleanMem();
}

MusicMood* MusicMoodController::GetNewMood()
{
	int           numMoods = 0;
	MusicMood*    oldest = NULL;
	unsigned long oldestTime = LONG_MAX;
	for (MusicMood* mood = FirstMood; mood != NULL; mood = mood->Next)
	{
		if (mood->LastPlayed < oldestTime || oldest == NULL)
		{
			oldestTime = mood->LastPlayed;
			oldest = mood;
		}
		numMoods++;
	}
	if (numMoods >= MUSIC_MOOD_MAX_MOODS && oldest != NULL)
	{
		oldest->SetNumTracks(0);
		return oldest;
	}
	MusicMood* newMood = NEW(304) MusicMood;
	newMood->Next = FirstMood;
	FirstMood = newMood;
	return newMood;
}

void MusicMoodController::ReadDatabase(Archive* archive, bool local_player)
{
	UpdateCallback();
	if (archive != NULL)
	{
		if (local_player)
			CleanMem();
		unsigned long musicID;
		*archive >> musicID;
		while (musicID != 0)
		{
			if (local_player)
			{
				MusicMood* mood = GetNewMood();
				mood->MusicID = musicID;
				*archive >> mood->LastPlayed;
				int numTracks;
				*archive >> numTracks;
				mood->SetNumTracks(numTracks);
				int track;
				*archive >> track;
				while (track != 0)
				{
					track--;
					*archive >> mood->Emotions[track].Mood;
					*archive >> mood->Emotions[track].Fear;
					*archive >> track;
				}
			}
			else
			{
				unsigned long lastPlayed;
				*archive >> lastPlayed;
				int numTracks;
				*archive >> numTracks;
				int track;
				*archive >> track;
				while (track != 0)
				{
					track--;
					float mood;
					float fear;
					*archive >> mood;
					*archive >> fear;
					*archive >> track;
				}
			}
			*archive >> musicID;
		}
	}
	SendPacket();
}

void MusicMoodController::WriteDatabase(Archive* archive)
{
	UpdateCallback();
	if (archive != NULL)
	{
		for (MusicMood* mood = FirstMood; mood != NULL; mood = mood->Next)
		{
			*archive << mood->MusicID;
			*archive << mood->LastPlayed;
			*archive << mood->NumTracks;
			for (int track = 0; track < mood->NumTracks; track++)
			{
				if (mood->Emotions[track].Mood != 0.0f || mood->Emotions[track].Fear != 0.0f)
				{
					*archive << track + 1;
					*archive << mood->Emotions[track].Mood;
					*archive << mood->Emotions[track].Fear;
				}
			}
			*archive << 0;
		}
		*archive << 0;
	}
}

void MusicMoodController::CleanMem()
{
	MusicMood* mood = FirstMood;
	while (mood != NULL)
	{
		MusicMood* next = mood->Next;
		delete mood;
		mood = next;
	}
	FirstMood = NULL;
	CurrentMood = NULL;
	CurrentMusicID = 0;
	CurrentTrack = 0;
	UpdateTimer = 0.0f;
}

void MusicMoodController::CheckCurrentMusicEmotion()
{
	if (CurrentMood != NULL)
		GetCurrentMusicEmotion();
}

MusicEmotion* MusicMoodController::GetCurrentMusicEmotion()
{
	if (CurrentMood != NULL)
	{
		if (CurrentTrack >= 1 && CurrentTrack <= (unsigned int)CurrentMood->NumTracks)
			return &CurrentMood->Emotions[CurrentTrack - 1];
		return &NullEmotion;
	}
	return NULL;
}

void MusicMoodController::GetCurrentMusic(unsigned long* music_id, unsigned int* track)
{
	if (music_id != NULL)
		*music_id = CurrentMusicID;
	if (track != NULL)
		*track = CurrentTrack;
}
