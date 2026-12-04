#ifndef BW1_DECOMP_CREDITS_ROOM_INCLUDED_H
#define BW1_DECOMP_CREDITS_ROOM_INCLUDED_H

#include "PictureRoom.h"

struct CallbackData;
class GameOSFile;

class CreditsRoom : public PictureRoomBase
{
public:
	// BW1W120 00e01e44
	static int HistoryPage;
	// BW1W120 00e01e6c
	static int NumNavigationDidYouKnows;
	// BW1W120 00e01e70
	static int NumCreatureDidYouKnows;
	// BW1W120 00e01e74
	static int NumVillageLifeDidYouKnows;
	// BW1W120 00e01e78
	static int NumMiraclesDidYouKnows;
	// BW1W120 00e01e7c
	static int NumMiscDidYouKnows;

	// Override methods

	// BW1W120 0078cbe0 BW1M119 012a80e0
	virtual bool32_t IsAvailable();
	// BW1W120 0078b2d0 BW1M119 012aa510
	virtual void Draw();
	// BW1W120 0078b520 BW1M119 012aa490
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 0078b540 BW1M119 012aa430
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0078b240 BW1M119 012a71d0
	virtual void TriggerIntroCamera(bool param_1, Zoomer3d* param_2, Zoomer3d* param_3);
	// BW1W120 0078c7d0 BW1M119 012a8360
	virtual void InitEngine();
	// BW1W120 0078cab0 BW1M119 012a8170
	virtual void CloseEngine();
	// BW1W120 0078b280 BW1M119 012aa7a0
	virtual void PreToolTipProcess();
	// BW1W120 0078b230 BW1M119 012a7180
	virtual void MakeScrollText(LH3DTexture* texture);

	// Constructors

	// BW1W120 0078b0b0 BW1M119 012aa830
	CreditsRoom();

	// Non-virtual methods

	// BW1W120 0078d420 BW1M119 012a7250
	void Clear();

	// Static methods

	// BW1W120 0078ce70 BW1M119 012a79e0
	static void DYKSave(GameOSFile& file);
	// BW1W120 0078d150 BW1M119 012a7540
	static void DYKLoad(GameOSFile& file);
	// BW1W120 0078cc10 BW1M119 010810f0
	static bool32_t HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category);
	// BW1W120 0078cd20 BW1M119 012a7e30
	static void AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category);
	// BW1W120 0078bda0 BW1M119 012a90f0
	static void MakeCreditsText(int page);
	// BW1W120 0078c040 BW1M119 012a8fa0
	static void MakeNavigationText(int page);
	// BW1W120 0078c110 BW1M119 012a8e50
	static void MakeCreatureText(int page);
	// BW1W120 0078c1e0 BW1M119 012a8d00
	static void MakeVillageLifeText(int page);
	// BW1W120 0078c2b0 BW1M119 012a8bb0
	static void MakeMiraclesText(int page);
	// BW1W120 0078c380 BW1M119 012a8a60
	static void MakeMiscText(int page);
	// BW1W120 0078c450 BW1M119 012a8740
	static void MakeHistoryText(int page);
	// BW1W120 0078b590 BW1M119 012aa1e0
	static bool32_t CreditsScrollCreditsGet(CallbackData& data);
	// BW1W120 0078b560 BW1M119 012aa390
	static bool32_t CreditsScrollCreditsSet(CallbackData& data);
	// BW1W120 0078b6c0 BW1M119 012a9f90
	static bool32_t CreditsScrollNavigationGet(CallbackData& data);
	// BW1W120 0078b680 BW1M119 012aa140
	static bool32_t CreditsScrollNavigationSet(CallbackData& data);
	// BW1W120 0078b7f0 BW1M119 012a9d40
	static bool32_t CreditsScrollCreatureGet(CallbackData& data);
	// BW1W120 0078b7b0 BW1M119 012a9ef0
	static bool32_t CreditsScrollCreatureSet(CallbackData& data);
	// BW1W120 0078b920 BW1M119 012a9af0
	static bool32_t CreditsScrollVillageLifeGet(CallbackData& data);
	// BW1W120 0078b8e0 BW1M119 012a9ca0
	static bool32_t CreditsScrollVillageLifeSet(CallbackData& data);
	// BW1W120 0078ba50 BW1M119 012a98a0
	static bool32_t CreditsScrollMiraclesGet(CallbackData& data);
	// BW1W120 0078ba10 BW1M119 012a9a50
	static bool32_t CreditsScrollMiraclesSet(CallbackData& data);
	// BW1W120 0078bb80 BW1M119 012a9650
	static bool32_t CreditsScrollMiscalaneusGet(CallbackData& data);
	// BW1W120 0078bb40 BW1M119 012a9800
	static bool32_t CreditsScrollMiscalaneusSet(CallbackData& data);
	// BW1W120 0078bcb0 BW1M119 012a93f0
	static bool32_t CreditsScrollTextHistoryGet(CallbackData& data);
	// BW1W120 0078bc70 BW1M119 012a95b0
	static bool32_t CreditsScrollTextHistorySet(CallbackData& data);
};

#endif /* BW1_DECOMP_CREDITS_ROOM_INCLUDED_H */
