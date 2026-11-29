#ifndef BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H
#define BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H

// Forward Declares

class GPlayer;

class RandomBuildingPlacement
{
public:
	// BW1W120 00d4f55c
	static float BrushRadius;
	// BW1W120 00d4f560
	static float BrushDepth;
	// BW1W120 00d4f564
	static float BrushWidth;
	// BW1W120 00d4f594
	static GPlayer* PlacementPlayer;

	// BW1W120 006de6d0 BW1M119 null
	static float GetAngleSubtended(float near_distance, float width);
	// BW1W120 006dfe60 BW1M119 null
	static char* LoadTribeBrush(int tribe_index);
	// BW1W120 006dff60 BW1M119 null
	static char* LoadFeaturesBrush(char* tribe_name);
};

#endif /* BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H */
