#ifndef BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H
#define BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H

// Forward Declares

class GPlayer;
class Town;
class WorshipSite;
struct MapCoords;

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

	class AltitudeRange
	{
	public:
		float Highest;
		float Lowest;
		float Average;
		float Range;

		// BW1W120 006de700 BW1M119 null
		void Measure(const MapCoords& centre, float radius);
	};

	// BW1W120 006de6d0 BW1M119 null
	static float GetAngleSubtended(float near_distance, float width);
	// BW1W120 006decd0 BW1M119 null
	static void GetCurrentCitadelPos(MapCoords* pos);
	// BW1W120 006df3d0 BW1M119 null
	static float GetPlayerDistanceScale(Town* town);
	// BW1W120 006dfa40 BW1M119 null
	static void AddSpells(Town* town, int count);
	// BW1W120 006df8d0 BW1M119 null
	static void AddTribeSpells(Town* town, WorshipSite* worship_site);
	// BW1W120 006dfe60 BW1M119 null
	static char* LoadTribeBrush(int tribe_index);
	// BW1W120 006dff60 BW1M119 null
	static char* LoadFeaturesBrush(char* tribe_name);
};

#endif /* BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H */
