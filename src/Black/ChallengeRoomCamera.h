#ifndef BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "InnerCamera.h" /* For struct InnerCamera */

#define CHALLENGE_ROOM_DOOR_HIT_RADIUS  87.0f
#define CHALLENGE_ROOM_DEFAULT_BLEND    0.6f
#define CHALLENGE_ROOM_DEFAULT_ZOOM     6.0f
#define CHALLENGE_ROOM_INITIAL_ZOOM_MIN 9.0f
#define CHALLENGE_ROOM_INITIAL_ZOOM_MAX 80.0f
#define CHALLENGE_ROOM_ZOOM_BLEND_SCALE 0.6f
#define CHALLENGE_ROOM_ZOOM_SPEED       30.0f
#define CHALLENGE_ROOM_BLEND_SPEED      1.85f
#define CHALLENGE_ROOM_AUTO_TURN_SPEED  0.25f
#define CHALLENGE_ROOM_DOOR_POS_OFFSET  LHPoint(40.0f, 16.0f, 0.0f)
#define CHALLENGE_ROOM_DOOR_FOC_OFFSET  LHPoint(20.0f, 10.0f, 0.0f)

struct ChallengeRoomCamera : public InnerCamera
{
	Zoomer  HeadingZoomer;
	Zoomer  BlendZoomer;
	Zoomer  ZoomZoomer;
	float   TargetHeading;
	float   TargetBlend;
	float   TargetZoom;
	float   ZoomMin;
	float   ZoomMax;
	int32_t ClickedDoor;
	int32_t RoomType;
	LHPoint CameraPoints[4];
	uint8_t CameraFlag;
	LHPoint StartPosition;
	bool    ClickConsumed;

	// Override methods

	// BW1W120 00785300 BW1M119 011bf8a0
	virtual void Init(char* camera_file);
	// BW1W120 00785250 BW1M119 011bfa50
	virtual void Reinit();
	// BW1W120 007854c0 BW1M119 011bf840
	virtual void Close();
	// BW1W120 007854d0 BW1M119 011bf7d0
	virtual void Update(InnerRoom* room, float delta_time, int move_held, int apply_held, const LHCoord& coord,
	                    bool active);
	// BW1W120 007859d0 BW1M119 011be730
	virtual void UpdateMain(InnerRoom* room, float delta_time, int move_held, int apply_held, const LHCoord& coord,
	                        bool active);
	// BW1W120 00785500 BW1M119 011bf700
	virtual void UpdateState(InnerRoom* room, float delta_time, int move_held, int apply_held, const LHCoord& coord,
	                         bool active);

	// BW1W120 00785580 BW1M119 011bf2f0
	void CalcPosFoc(LHPoint* position, LHPoint* focus, InnerRoom* room);
};

static_assert(sizeof(ChallengeRoomCamera) == 0x55c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H */
