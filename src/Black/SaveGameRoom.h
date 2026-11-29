#ifndef BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H
#define BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <re_common.h> /* For bool32_t */

#include "PictureRoom.h" /* For struct PictureRoomBase */

// Forward Declares

struct CallbackData;
struct ControlDescriptionData;
struct LH3DMaterial;
struct SetupBox;
struct SetupControl;

enum SAVE_GAME_ROOM_SLOT
{
	SAVE_GAME_ROOM_LAST_NORMAL_SLOT = 14,
	SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT = 15,
	SAVE_GAME_ROOM_LAST_CIRCLE_SLOT = 17,
	SAVE_GAME_ROOM_INSTANT_SAVE_SLOT = 19,
	SAVE_GAME_ROOM_AUTO_SAVE_SLOT = 20,
};

#define SAVE_GAME_ROOM_CONTROL_COUNT         85
#define SAVE_GAME_ROOM_PICTURE_FILENAME_SIZE 64
#define SAVE_GAME_ROOM_SCROLL_TEXT_SIZE      0x2000
#define SAVE_GAME_ROOM_EXIT_DOOR             5
#define SAVE_GAME_ROOM_SCROLL_CAMERA_PITCH   (-30.0f)
#define SAVE_GAME_ROOM_CIRCLE_SLOT_COUNT     (SAVE_GAME_ROOM_LAST_CIRCLE_SLOT - SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1)

struct TempleSaveGame
{
	wchar_t       Name[128];
	unsigned long Slot; /* 0x100 */
	wchar_t       DateAndTime[128];

	// BW1W120 0078f730 BW1M119 inlined
	TempleSaveGame(long slot);
	// BW1W120 0078f760 BW1M119 014dc290
	~TempleSaveGame();

	// BW1W120 0078f770 BW1M119 014dbf60
	void UpdateDateAndTime();
};

class SaveGameRoom : public PictureRoomBase
{
public:
	// BW1W120 00e05f28
	static wchar_t SaveGameName[64];
	// BW1W120 00e05fbc
	static bool32_t CurrentSlotUsed;
	// BW1W120 00e05fc0
	static long CurrentSlot;
	// BW1W120 00e05fc4
	static TempleSaveGame* CurrentSaveGame;
	// BW1W120 00e05ef4
	static wchar_t ToolTipSlotName[];

	// BW1W120 00c28968
	static bool32_t (*ControlSetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28abc
	static bool32_t (*ControlGetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28c10
	static ControlDescriptionData Controls[SAVE_GAME_ROOM_CONTROL_COUNT];

	// Static methods

	// BW1W120 00792fb0 BW1M119 014d38b0
	static void InstantSaveGame(long slot);
	// BW1W120 00792ca0 BW1M119 014d3b80
	static void SaveGame();
	// BW1W120 00793380 BW1M119 014d3580
	static void InstantLoadGame(long slot);

	// BW1W120 007923a0 BW1M119 014d4ca0
	static bool32_t CreateSaveGameFiles(char* path);

	// BW1W120 007934c0 BW1M119 014d3210
	static void DeleteGame();

	// BW1W120 00793680 BW1M119 014d3150
	static void __stdcall SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007936b0 BW1M119 014d3000
	static void __stdcall LoadGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007937b0 BW1M119 014d2f60
	static void __stdcall DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);

	// BW1W120 00792650 BW1M119 014d4890
	static void FindPictureAndUVHiRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 007926b0 BW1M119 014d47e0
	static void MakeHiResPicture(unsigned long slot);
	// BW1W120 00792700 BW1M119 014d46f0
	static void FindPictureAndUVLoRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 00792780 BW1M119 inlined
	static LH3DMaterial* FindPictureAndUV(unsigned long slot, float& u0, float& v0, float& u1, float& v1);
	// BW1W120 00792850 BW1M119 014d4620
	static void InitPictureTextures();
	// BW1W120 007928a0 BW1M119 inlined
	static void ReloadPictureTextures();
	// BW1W120 007928d0 BW1M119 014d4550
	static void DestroyPictureTextures();

	// BW1W120 00790940 BW1M119 inlined
	static void FindTextureFilenameHiRes(char* filename, unsigned long slot);
	// BW1W120 00790960 BW1M119 inlined
	static void FindTextureFilenameHiResAlpha(char* filename, unsigned long slot);
	// BW1W120 00790980 BW1M119 inlined
	static void FindTextureFilenameLoRes(char* filename, unsigned long slot);
	// BW1W120 007909a0 BW1M119 inlined
	static void FindTextureFilenameTemporary(char* filename);
	// BW1W120 007909c0 BW1M119 014dacd0
	static void FindTextureFilenameHiResWithPath(char* path, unsigned long slot);
	// BW1W120 00790a20 BW1M119 inlined
	static void FindTextureFilenameHiResAlphaWithPath(char* path, unsigned long slot);
	// BW1W120 00790a80 BW1M119 014dac00
	static void FindTextureFilenameLoResWithPath(char* path, unsigned long slot);
	// BW1W120 00790ae0 BW1M119 014dab40
	static void FindTextureFilenameTemporaryWithPath(char* path);

	// BW1W120 00792910 BW1M119 014d43c0
	static bool32_t SaveGameInfo(char* path, TempleSaveGame* save_game);
	// BW1W120 00792a20 BW1M119 014d41f0
	static bool32_t LoadGameInfo(char* path, TempleSaveGame* save_game, long slot);

	// BW1W120 00793910 BW1M119 014d2950
	static bool32_t HasPictureIndexGotAChallenge(unsigned long slot);
	// BW1W120 00792110 BW1M119 014d4d30
	static void MakeScrollText(bool32_t use_scroll_submesh);

	// BW1W120 00791f90 BW1M119 014d4ff0
	static bool32_t SaveGameScrollGet(CallbackData& data);
	// BW1W120 00791f30 BW1M119 014d5260
	static bool32_t SaveGameScrollSet(CallbackData& data);

	// BW1W120 00792c90 BW1M119 inlined
	static void ShowSaveGameDialog();

	// BW1W120 00792b70 BW1M119 014d4150
	static bool32_t ComfirmForLoadGame();
	// BW1W120 00792bd0 BW1M119 014d40b0
	static bool32_t ComfirmForSaveGame();
	// BW1W120 00792c30 BW1M119 014d4010
	static bool32_t ComfirmForDeleteGame();

	// BW1W120 00790c00 BW1M119 014da500
	static bool32_t SaveGamePictureGet(CallbackData& data, unsigned long slot);
	// BW1W120 00790b30 BW1M119 014daa00
	static bool32_t SaveGamePictureSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791280 BW1M119 014d9df0
	static bool32_t SaveGameDeleteButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00791260 BW1M119 014d9f60
	static bool32_t SaveGameDeleteButtonSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791190 BW1M119 014da000
	static bool32_t SaveGameLoadButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00791100 BW1M119 014da160
	static bool32_t SaveGameLoadButtonSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791050 BW1M119 014da270
	static bool32_t SaveGameSaveButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00790f80 BW1M119 014da3a0
	static bool32_t SaveGameSaveButtonSet(CallbackData& data, unsigned long slot);

	// Override methods

	// BW1W120 007937e0 BW1M119 014d2ec0
	virtual bool32_t IsAvailable();
	// BW1W120 007938e0 BW1M119 014d2a50
	virtual void OnEnterRoom();
	// BW1W120 007901e0 BW1M119 014db6d0
	virtual void PreToolTipProcess();
	// BW1W120 0078fb00 BW1M119 014dbc00
	virtual void CloseEngine();
	// BW1W120 007908f0 BW1M119 014dae80
	virtual void Update();
	// BW1W120 00790900 BW1M119 014dae00
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00790920 BW1M119 014dada0
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);

	// Non-virtual methods

	// BW1W120 00793860 BW1M119 014d2ad0
	void Clear();

	// Constructors

	// BW1W120 0078f960 BW1M119 014dbe00
	SaveGameRoom();
	// BW1W120 0078fa70 BW1M119 null
	~SaveGameRoom();
};

#endif /* BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H */
