#ifndef BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H
#define BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H

#include <stdio.h> /* For FILE */

#include "AutoVoiceParams.h" /* For struct VoiceKey */

#define VOICE_KEY_LIST_START_SIZE 4

class VoiceKeyList
{
public:
	int       Count;   /* 0x0 */
	int       Size;    /* 0x4 */
	VoiceKey* Keys;    /* 0x8 */
	int       Current; /* 0xc */

	// BW1W120 005c3dc0 BW1M119 null
	void Add(VoiceKey& key);
	// BW1W120 005c3e40 BW1M119 null
	void Delete(float time);
	// BW1W120 005c3e60 BW1M119 null
	void Delete(int index);
	// BW1W120 005c3eb0 BW1M119 null
	void Insert(int index, VoiceKey& key);
	// BW1W120 005c3fe0 BW1M119 null
	VoiceKey Interp(float time, int param_2, int count);
	// BW1W120 005c4060 BW1M119 null
	float GetPrevTime(float time);
	// BW1W120 005c40b0 BW1M119 null
	float GetNextTime(float time);
	// BW1W120 005c40f0 BW1M119 null
	int Find(float time);
	// BW1W120 005c4180 BW1M119 null
	void Clear();
	// BW1W120 005c41a0 BW1M119 null
	void Load(FILE* file);
	// BW1W120 005c4270 BW1M119 null
	void Save(FILE* file, int count);
};

#endif /* BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H */
