#ifndef BW1_DECOMP_WORLD_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_WORLD_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/Zoomer.h> /* For struct Zoomer */

#include "InnerCamera.h" /* For struct InnerCamera */

// Forward Declares

struct InnerRoom;
struct LHCoord;
struct Zoomer3d;

enum WORLD_ROOM_DOOR
{
	WORLD_ROOM_DOOR_CREATURE = 0,
	WORLD_ROOM_DOOR_GAME_OPTIONS = 1,
	WORLD_ROOM_DOOR_EXIT = 2,
	WORLD_ROOM_DOOR_UNIVERSE = 3,
	WORLD_ROOM_DOOR_CREDITS = 4,
	WORLD_ROOM_DOOR_SAVE_GAME = 5,
	WORLD_ROOM_DOOR_CHALLENGE = 7,
};

struct WorldRoomCamera : public InnerCamera
{
	uint32_t Dragging;
	Zoomer   PanZoomer;
	Zoomer   ZoomLevelZoomer;
	float    ZoomVelocity;
	float    ZoomLevel;
	int      SelectedDoor;
	float    Heading;
	float    Pitch;

	// Override methods

	// BW1W120 0079f960 BW1M119 015b1da0
	virtual void Init(char* camera_file);
	// BW1W120 0079fa30 BW1M119 015b1d50
	virtual void Close();
	// BW1W120 0079fb90 BW1M119 015b1b40
	virtual void Update(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
	                    bool active);
	// BW1W120 0079fcf0 BW1M119 015b0380
	virtual void UpdateMain(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
	                        bool active);
	// BW1W120 0079fbc0 BW1M119 015b19f0
	virtual void UpdateState(InnerRoom* room, float delta_time, int mouse_x, int mouse_y, const LHCoord& mouse_pos,
	                         bool active);
	// BW1W120 0079fa40 BW1M119 015b1bb0
	virtual void TriggerIntro(bool trigger, Zoomer3d* position, Zoomer3d* focus);

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	WorldRoomCamera() {}
};
static_assert(sizeof(WorldRoomCamera) == 0x4e4, "Data type is of wrong size");

#endif /* BW1_DECOMP_WORLD_ROOM_CAMERA_INCLUDED_H */
