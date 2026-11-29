#include "RandomBuildingPlacement.h"
#include <math.h>  /* For asin, sqrt */
#include <stdio.h> /* For sprintf */

#include <Lionhead/LHFile/ver3.0/LHDir.h>            /* For struct LHDir */
#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */

#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Rand.h"              /* For GAME_RAND */
#include "Setup.h"             /* For class GSetup */
#include "SetupGameData.h"     /* For class setupgamedata */
#include "TribeInfo.h"         /* For class GTribeInfo */

GPlayer*      RandomBuildingPlacement::PlacementPlayer;
float         RandomBuildingPlacement::BrushWidth;
float         RandomBuildingPlacement::BrushDepth;
float         RandomBuildingPlacement::BrushRadius;
setupgamedata setupgamedata::Current;
static char   TribeBrushFile[256];
static char   FeaturesBrushFile[256];

float RandomBuildingPlacement::GetAngleSubtended(float near_distance, float width)
{
	float distance = sqrt((near_distance + width) * (near_distance + width) + width * width);
	return 2.0f * asin(width / distance);
}

char* RandomBuildingPlacement::LoadTribeBrush(int tribe_index)
{
	LHReleasedOSFile file;
	LHDir            dir;
	int              count = 0;

	sprintf(TribeBrushFile, "scripts\\brushes\\%s\\%s*.txt",
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type],
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type]);
	if (file.DirFindFirst(TribeBrushFile, &dir, FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NORMAL) == LH_FILE_RESULT_OK)
	{
		count = 1;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			count++;
		}
		file.DirFindEnd(&dir);
	}
	sprintf(TribeBrushFile, "scripts\\brushes\\%s\\%s_%u.txt",
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type],
	        GTribeInfo::TribeTextArray[GTribeInfo::Infos[tribe_index].type], GAME_RAND(745, count) + 1);
	GSetup::LoadBrushSize(TribeBrushFile);
	return TribeBrushFile;
}

char* RandomBuildingPlacement::LoadFeaturesBrush(char* tribe_name)
{
	LHReleasedOSFile file;
	LHDir            dir;
	int              count = 0;

	sprintf(FeaturesBrushFile, "scripts\\brushes\\features\\%s\\%s*.txt", tribe_name, tribe_name);
	if (file.DirFindFirst(FeaturesBrushFile, &dir, FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NORMAL) == LH_FILE_RESULT_OK)
	{
		count = 1;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			count++;
		}
		file.DirFindEnd(&dir);
	}
	int number = GAME_RAND(768, count) + 1;
	sprintf(FeaturesBrushFile, "scripts\\brushes\\%s\\%s_%u.txt", tribe_name, tribe_name, number);
	sprintf(FeaturesBrushFile, "scripts\\brushes\\features\\%s\\%s_%u.txt", tribe_name, tribe_name, number);
	GSetup::LoadBrushSize(FeaturesBrushFile);
	return FeaturesBrushFile;
}
