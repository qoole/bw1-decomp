#ifndef BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

// Forward Declares

class EditorIconShow;
struct LHRegion;
template <typename T> class EditorIconSlider;

class EditorIconPlace
{
public:
	EditorIconShow*                  Owner; /* 0x0 */
	EditorIconSlider<unsigned long>* Slider;
	unsigned long                    ScrollPosition;
	int                              StartY;
	int                              Y; /* 0x10 */
	int                              X;
	bool32_t                         HasSlider;
	uint32_t                         Height;

	// BW1W120 00be92f8
	static int Indent;

	// BW1W120 005229c0
	EditorIconPlace();
	// BW1W120 005229e0
	~EditorIconPlace();

	// BW1W120 00522a00
	void SetOwner(EditorIconShow* owner);
	// BW1W120 00522b60
	int Start(int x, int y, int height);
	// BW1W120 00522cb0 BW1M119 inlined
	bool32_t IsOwnerScrollable();
	// BW1W120 00522cc0 BW1M119 inlined
	LHRegion* GetOwnerRegion();
	// BW1W120 00522cd0 BW1M119 012bbc20
	int GetAvailWidth();
};
static_assert(sizeof(EditorIconPlace) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H */
