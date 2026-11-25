#include "HelpDudeLipSync.h"

#include <string.h> /* For memcpy, memmove */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

void VoiceKeyList::Add(VoiceKey& key)
{
	float time = key.Time;
	int   index = Find(time);
	if (index < 0)
	{
		Insert(0, key);
	}
	else if (index < Count && Keys[index].Time == time)
	{
		Keys[index] = key;
	}
	else
	{
		Insert(index + 1, key);
	}
}

void VoiceKeyList::Delete(float time)
{
	int index = Find(time);
	if (index >= 0)
	{
		Delete(index);
	}
}

void VoiceKeyList::Delete(int index)
{
	if (index < Count && index >= 0)
	{
		Count--;
		memmove(&Keys[index], &Keys[index + 1], (Count - index) * sizeof(VoiceKey));
		Current = 0;
	}
}

void VoiceKeyList::Insert(int index, VoiceKey& key)
{
	if (Keys == NULL)
	{
		Size = VOICE_KEY_LIST_START_SIZE;
		Count = 0;
		Keys = NEW(55) VoiceKey[VOICE_KEY_LIST_START_SIZE];
	}
	if (Count >= Size)
	{
		Size *= 2;
		VoiceKey* keys = NEW(60) VoiceKey[Size];
		memcpy(keys, Keys, Count * sizeof(VoiceKey));
		delete[] Keys;
		Keys = keys;
	}
	memmove(&Keys[index + 1], &Keys[index], (Count - index) * sizeof(VoiceKey));
	Keys[index] = key;
	Count++;
}

VoiceKey VoiceKeyList::Interp(float time, int param_2, int count)
{
	if (Count == 0)
	{
		VoiceKey key;
		key.Time = time;
		return key;
	}
	VoiceKey* from = &Keys[0];
	VoiceKey* to = &Keys[Count - 1];
	int       index = Find(time);
	if (index >= 0)
	{
		from = &Keys[index];
	}
	if (index + 1 < Count)
	{
		to = &Keys[index + 1];
	}
	return VoiceKey::Interp(from, to, time, count);
}

float VoiceKeyList::GetPrevTime(float time)
{
	int index = Find(time);
	if (index >= 0)
	{
		if (Keys[index].Time == time)
		{
			index--;
		}
	}
	if (index < 0)
	{
		return 0.0f;
	}
	return Keys[index].Time;
}

float VoiceKeyList::GetNextTime(float time)
{
	int index = Find(time) + 1;
	if (index < 0)
	{
		return 0.0f;
	}
	if (index >= Count)
	{
		return time;
	}
	return Keys[index].Time;
}

int VoiceKeyList::Find(float time)
{
	if (Keys == NULL || Count < 1)
	{
		return -1;
	}
	if (Current >= Count)
	{
		Current = Count - 1;
	}
	if (Current < 0)
	{
		Current = 0;
	}
	while (Current < Count && Keys[Current].Time <= time)
	{
		Current++;
	}
	Current--;
	while (Current >= 0 && Keys[Current].Time > time)
	{
		Current--;
	}
	return Current;
}

void VoiceKeyList::Clear()
{
	delete[] Keys;
	Size = 0;
	Count = 0;
	Keys = NULL;
}

void VoiceKeyList::Load(FILE* file)
{
	int count;

	Clear();
	fread(&Count, 1, sizeof(Count), file);
	fread(&count, 1, sizeof(count), file);
	Size = Count;
	if (Count == 0)
	{
		Keys = NULL;
		return;
	}
	Keys = NEW(135) VoiceKey[Count];
	for (int i = 0; i < Count; i++)
	{
		fread(&Keys[i].Time, 1, sizeof(float), file);
		fread(Keys[i].Weight, count, sizeof(float), file);
	}
}

void VoiceKeyList::Save(FILE* file, int count)
{
	fwrite(&Count, 1, sizeof(Count), file);
	fwrite(&count, 1, sizeof(count), file);
	for (int i = 0; i < Count; i++)
	{
		fwrite(&Keys[i].Time, 1, sizeof(float), file);
		fwrite(Keys[i].Weight, count, sizeof(float), file);
	}
}
