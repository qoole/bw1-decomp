#ifndef BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include "InnerCamera.h" /* For struct InnerCamera */

enum CREATURE_ROOM_GROUP
{
	CREATURE_ROOM_GROUP_NONE = -1,
	CREATURE_ROOM_GROUP_0 = 0,
	CREATURE_ROOM_GROUP_CREATURE = 1,
	CREATURE_ROOM_GROUP_ATTACK_DUMMIES = 2,
	CREATURE_ROOM_GROUP_MAGIC_PLINTHS = 3,
	CREATURE_ROOM_GROUP_EXIT = 4,
};

// Forward Declares

struct InnerRoom;
struct LHCoord;

class CreatureRoomCamera : public InnerCamera
{
public:
	float    TransitionTime;
	float    TransitionDuration;
	LHPoint  SavedPosition;
	float    Heading;
	float    Pitch;
	float    TargetHeading;
	float    TargetPitch;
	LHPoint  FocusPosition;
	LHPoint  FocusFocus;
	uint32_t Dragging;
	int32_t  FocusedGroup;
	int32_t  HoveredGroup;
	float    HoveredGroupValue;
	float    HeadingSpeed;
	float    PitchSpeed;
	int32_t  LastHitDoor;

	// Override methods

	// BW1W120 00789da0 BW1M119 0128cb40
	virtual void Init(char* param_1);
	// BW1W120 00789e00 BW1M119 0128caf0
	virtual void Close();
	// BW1W120 00789e10 BW1M119 0128ca80
	virtual void Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                    bool param_6);
	// BW1W120 0078a3e0 BW1M119 0128b7f0
	virtual void UpdateMain(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                        bool param_6);
	// BW1W120 00789e40 BW1M119 0128c910
	virtual void UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                         bool param_6);

	// Non-virtual methods

	// BW1W120 00789fa0 BW1M119 0128c770
	void FocusOnGroup(InnerRoom* room, int group);
	// BW1W120 0078a0c0 BW1M119 0128c460
	void CalcPosFoc(LHPoint* position, LHPoint* focus, InnerRoom* room);
};
static_assert(sizeof(CreatureRoomCamera) == 0x4c4, "Data type is of wrong size");

static_assert(sizeof(CreatureRoomCamera) == 0x4c4, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H */
