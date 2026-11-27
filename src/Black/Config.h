#ifndef BW1_DECOMP_CONFIG_INCLUDED_H
#define BW1_DECOMP_CONFIG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <Lionhead/LHFile/ver3.0/LHReleasedOSFile.h> /* For class LHReleasedOSFile */

// Forward Declares

class CameraModeNew3;
struct LHPoint;
struct MapCoords;

struct Config
{
	LHReleasedOSFile file;    /* 0x0 */
	int              LastFPS; /* 0x10c */
	CameraModeNew3*  CameraMode;
	// BW1W120 inlined BW1M119 inlined
	Config() { Init(); }
	~Config() { CloseDown(); }
	// BW1W120 0046b750 BW1M119 010c2170
	void CloseDown();

	// Non-virtual methods

	// BW1W120 0046af20 BW1M119 010c2ba0
	void Init();
	// BW1W120 0046b1f0 BW1M119 010c2810
	void Process();
	// BW1W120 0046b290 BW1M119 010c24b0
	void ProcessOneGameTurn();
	// BW1W120 0046b5e0 BW1M119 010c2400
	void Record(char* text);
	// BW1W120 0046b630 BW1M119 010c22b0
	void Record(char* text, MapCoords& coords);
	// BW1W120 0046b6b0 BW1M119 010c21c0
	void Record(char* text, LHPoint& point);
};

// BW1W120 0046b050 BW1M119 null
void ConfigSetCamera(int game_turn);
// BW1W120 0046b0b0 BW1M119 010c2950
int ConfigGetFPS();

#endif /* BW1_DECOMP_CONFIG_INCLUDED_H */
