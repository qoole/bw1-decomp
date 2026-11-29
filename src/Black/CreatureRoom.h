#ifndef BW1_DECOMP_CREATURE_ROOM_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "TempleRoom.h" /* For struct TempleRoom */

#define CREATURE_ROOM_CONTROL_COUNT 4

class CreatureRoom : public TempleRoom
{
public:
	// BW1W120 007899f0 BW1M119 01093ca0
	static void ProcessScreenShot();
	// BW1W120 00789a70 BW1M119 012869e0
	static void TakeScreenShot(uint8_t index, wchar_t* name);
	// BW1W120 00d96270
	static bool32_t CreatureInTemple;
	// BW1W120 00c27838
	static bool32_t (*ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27848
	static bool32_t (*ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27858
	static ControlDescriptionData Controls[CREATURE_ROOM_CONTROL_COUNT];
	// BW1W120 00dd0c10
	static char ScreenShotFileName[0x104];
	// BW1W120 00dd0d14
	static unsigned long MagicScrollNumLines;
	// BW1W120 00dd0d18
	static wchar_t MagicScrollText[0x2000];
	// BW1W120 00dd4d18
	static unsigned long PersonalityScrollNumLines;
	// BW1W120 00dd4d1c
	static wchar_t PersonalityScrollText[0x2000];
	// BW1W120 00dd8d1c
	static unsigned long ActionsLearntScrollNumLines;
	// BW1W120 00dd8d20
	static wchar_t ActionsLearntScrollText[0x2000];
	// BW1W120 00ddcd20
	static unsigned long CreatureScrollNumLines;
	// BW1W120 00ddcd24
	static wchar_t CreatureScrollText[0x2000];
	// BW1W120 00de0fb4
	static long CreatureScrollOffset;
	// BW1W120 00de0fb8
	static long ActionsLearntScrollOffset;
	// BW1W120 00de0fbc
	static long PersonalityScrollOffset;
	// BW1W120 00de0fc0
	static long MagicScrollOffset;
	// BW1W120 00de0fc4
	static uint8_t* ScreenShotBuffer;
	// BW1W120 00de0fc8
	static LH3DTexture* CreatureScrollTexture;
	// BW1W120 00de0fcc
	static LH3DMaterial* CreatureScrollMaterial;
	// BW1W120 00de0fd0
	static LH3DTexture* ActionsLearntScrollTexture;
	// BW1W120 00de0fd4
	static LH3DMaterial* ActionsLearntScrollMaterial;
	// BW1W120 00de0fd8
	static LH3DTexture* PersonalityScrollTexture;
	// BW1W120 00de0fdc
	static LH3DMaterial* PersonalityScrollMaterial;
	// BW1W120 00de0fe0
	static LH3DTexture* MagicScrollTexture;
	// BW1W120 00de0fe4
	static LH3DMaterial* MagicScrollMaterial;
	// BW1W120 00de0fec
	static bool32_t ToolTipSet;
	// BW1W120 00de0ff0
	static SubmeshName* ActionsLearntScrollSubMesh;
	// BW1W120 00de0ff4
	static SubmeshName* PersonalityScrollSubMesh;
	// BW1W120 00de0ff8
	static SubmeshName* MagicScrollSubMesh;
	// BW1W120 00de0ffc
	static SubmeshName* CreatureScrollSubMesh;
	// BW1W120 00de1000
	static int SelectedScroll;
	// BW1W120 00de1004
	static bool32_t ScrollSubMeshFocused;

	uint8_t  field_0xec[0x380];
	uint32_t field_0x46c;
	uint8_t  field_0x470[0x68];

	// Override methods

	// BW1W120 00789b30 BW1M119 01286900
	virtual bool32_t IsAvailable();
	// BW1W120 00788630 BW1M119 01288620
	virtual void DrawAdditional(bool reflection);
	// BW1W120 00786840 BW1M119 0128a7f0
	virtual void Draw();
	// BW1W120 00787120 BW1M119 0128a750
	virtual void Update();
	// BW1W120 00787160 BW1M119 0128a6d0
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00787180 BW1M119 0128a670
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 007878e0 BW1M119 01288b10
	virtual void InitEngine();
	// BW1W120 007871a0 BW1M119 0128a370
	virtual void CloseEngine();
	// BW1W120 007866c0 BW1M119 0128b380
	virtual void PreToolTipProcess();
	// BW1W120 007866a0 BW1M119 012866d0
	virtual void MakeScrollText(LH3DTexture* texture) {}
	// BW1W120 00787420 BW1M119 01289ad0
	virtual void UpdateBeltsAndMedals();

	// Constructors

	// BW1W120 007865e0 BW1M119 0128b530
	CreatureRoom();

	// BW1W120 00788a10 BW1M119 012883b0
	static void MakeCreatureScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00788c10 BW1M119 01288210
	static void MakeActionsLearntScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00788d20 BW1M119 01287e30
	static void MakePersonalityScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00789070 BW1M119 01287a60
	static void MakeMagicScrollText(bool32_t use_scroll_submesh);
	// BW1W120 007893c0 BW1M119 01287990
	static bool32_t CreatureScrollCreatureSet(CallbackData& data);
	// BW1W120 00789420 BW1M119 01287730
	static bool32_t CreatureScrollCreatureGet(CallbackData& data);
	// BW1W120 00789540 BW1M119 01287660
	static bool32_t CreatureScrollFightSet(CallbackData& data);
	// BW1W120 007895a0 BW1M119 01287400
	static bool32_t CreatureScrollFightGet(CallbackData& data);
	// BW1W120 007896d0 BW1M119 01287330
	static bool32_t CreatureScrollLikesSet(CallbackData& data);
	// BW1W120 00789730 BW1M119 012870d0
	static bool32_t CreatureScrollLikesGet(CallbackData& data);
	// BW1W120 00789860 BW1M119 01287000
	static bool32_t CreatureScrollMagicSet(CallbackData& data);
	// BW1W120 007898c0 BW1M119 01286da0
	static bool32_t CreatureScrollMagicGet(CallbackData& data);
	// BW1W120 00789c10 BW1M119 01286720
	void Clear();
};

// BW1W120 007867b0 BW1M119 0128b2e0
void ApplyCitadelColoring(unsigned long& colour, unsigned long& specular);

#endif /* BW1_DECOMP_CREATURE_ROOM_INCLUDED_H */
