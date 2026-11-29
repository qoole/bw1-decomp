#include "DanceShape.h"

#include <math.h>  /* For atan2, cos, sin, sqrt */
#include <stdio.h> /* For sprintf */

#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */

#include "Data.h" /* For class GData */
#include "Game.h" /* For class GGame */
#include "Rand.h" /* For class GRand */

#define DANCE_SHAPE_PI 3.1415926535

const DanceShapeInfo DanceShapeInfos[DANCE_SHAPE_LAST] = {
	{"Circle", MakeShape::MakeShapeCircle, "NoFile"},
	{"Wavey Circle", MakeShape::MakeShapeWaveyCircle, "NoFile"},
	{"Spiral", MakeShape::MakeShapeSpiral, "NoFile"},
	{"Loop", MakeShape::MakeShapeLoop, "NoFile"},
	{"Square", MakeShape::MakeShapeSquare, "NoFile"},
	{"Line (V)", MakeShape::MakeShapeLineVertical, "NoFile"},
	{"Line (H)", MakeShape::MakeShapeLineHorizontal, "NoFile"},
	{"Point", MakeShape::MakeShapePoint, "NoFile"},
	{"Triangle", MakeShape::MakeShapeTriangle, "NoFile"},
	{"Heart", MakeShape::MakeShapeHeart, "NoFile"},
	{"Octagon", MakeShape::MakeShapeOctagon, "NoFile"},
	{"Non-centred Line", MakeShape::MakeShapeNonCentredHorizontalLine, "NoFile"},
	{"RandomScatter", MakeShape::MakeShapeRandomScatter, "NoFile"},
	{"Star", MakeShape::LoadShape, "Star"},
	{"Man", MakeShape::LoadShape, "Man"},
	{"Cock", MakeShape::LoadShape, "Cock"},
	{"Fish", MakeShape::LoadShape, "Fish"},
	{"Lightning", MakeShape::LoadShape, "Lightning"},
	{"Figure Eight", MakeShape::LoadShape, "FigureEight"},
	{"Arc", MakeShape::LoadShape, "Arc"},
	{"A (letter)", MakeShape::LoadShape, "LetterA"},
	{"B (letter)", MakeShape::LoadShape, "LetterB"},
	{"C (letter)", MakeShape::LoadShape, "LetterC"},
	{"D (letter)", MakeShape::LoadShape, "LetterD"},
	{"E (letter)", MakeShape::LoadShape, "LetterE"},
	{"F (letter)", MakeShape::LoadShape, "LetterF"},
	{"G (letter)", MakeShape::LoadShape, "LetterG"},
	{"H (letter)", MakeShape::LoadShape, "LetterH"},
	{"I (letter)", MakeShape::LoadShape, "LetterI"},
	{"J (letter)", MakeShape::LoadShape, "LetterJ"},
	{"K (letter)", MakeShape::LoadShape, "LetterK"},
	{"L (letter)", MakeShape::LoadShape, "LetterL"},
	{"M (letter)", MakeShape::LoadShape, "LetterM"},
	{"N (letter)", MakeShape::LoadShape, "LetterN"},
	{"O (letter)", MakeShape::LoadShape, "LetterO"},
	{"P (letter)", MakeShape::LoadShape, "LetterP"},
	{"Q (letter)", MakeShape::LoadShape, "LetterQ"},
	{"R (letter)", MakeShape::LoadShape, "LetterR"},
	{"S (letter)", MakeShape::LoadShape, "LetterS"},
	{"T (letter)", MakeShape::LoadShape, "LetterT"},
	{"U (letter)", MakeShape::LoadShape, "LetterU"},
	{"V (letter)", MakeShape::LoadShape, "LetterV"},
	{"W (letter)", MakeShape::LoadShape, "LetterW"},
	{"X (letter)", MakeShape::LoadShape, "LetterX"},
	{"Y (letter)", MakeShape::LoadShape, "LetterY"},
	{"Z (letter)", MakeShape::LoadShape, "LetterZ"},
};

void GData::InitialiseShapes()
{
	for (uint32_t i = 0; i < DANCE_SHAPE_LAST; i++)
	{
		if (DanceShapeInfos[i].Make == MakeShape::LoadShape)
		{
			LoadShape(DanceShapeInfos[i].FileName, i);
		}
		else
		{
			DanceShapeInfos[i].Make(i);
		}
	}
}

void MakeShape::MakeShapeCircle(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * 65535.0);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * 65535.0);
	}
}

void MakeShape::MakeShapeWaveyCircle(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		double radius = sin(angle * 6.0) * 8191.0 + 65535.0;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * radius);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * radius);
	}
}

void MakeShape::MakeShapeSpiral(unsigned long shape)
{
	uint32_t i = 0;
	for (double angle = 0.0; angle < 6.0 * DANCE_SHAPE_PI; angle += 6.0 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS)
	{
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * angle * 3276.0);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * angle * 3276.0);
		i++;
		if (i >= DANCE_SHAPE_NUM_POINTS)
		{
			break;
		}
	}
}

void MakeShape::MakeShapeFlower(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		double radius = sin(angle * 5.0) * 21845.0 + 65535.0;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * radius);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * radius);
	}
}

void MakeShape::MakeShapeSquare(unsigned long shape)
{
	uint32_t index = 0;
	uint32_t i;
	for (i = 0; i < 64; i++)
	{
		DanceShapePoints[shape][index].x = -65535;
		DanceShapePoints[shape][index].z = (i - 32) * 2047;
		index++;
	}
	for (i = 0; i < 64; i++)
	{
		DanceShapePoints[shape][index].x = (i - 32) * 2047;
		DanceShapePoints[shape][index].z = 65535;
		index++;
	}
	for (i = 64; i > 0; i--)
	{
		DanceShapePoints[shape][index].x = 65535;
		DanceShapePoints[shape][index].z = (i - 32) * 2047;
		index++;
	}
	for (i = 64; i > 0; i--)
	{
		DanceShapePoints[shape][index].x = (i - 32) * 2047;
		DanceShapePoints[shape][index].z = -65535;
		index++;
	}
}

void MakeShape::MakeShapeDiamond(unsigned long shape)
{
	uint32_t index = 0;
	uint32_t i;
	for (i = 0; i < 64; i++)
	{
		DanceShapePoints[shape][index].x = -(int32_t)(i * 1023);
		DanceShapePoints[shape][index].z = i * 1023 - 65535;
		index++;
	}
	for (i = 0; i < 64; i++)
	{
		DanceShapePoints[shape][index].x = i * 1023 - 65535;
		DanceShapePoints[shape][index].z = i * 1023;
		index++;
	}
	for (i = 0; i < 64; i++)
	{
		DanceShapePoints[shape][index].x = i * 1023;
		DanceShapePoints[shape][index].z = 65535 - i * 1023;
		index++;
	}
	for (i = 63; i >= 0; i--)
	{
		DanceShapePoints[shape][index].x = i * 1023;
		DanceShapePoints[shape][index].z = i * 1023 - 65535;
		index++;
	}
}

void MakeShape::MakeShapeLineVertical(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = 0;
		DanceShapePoints[shape][i].z = i * (2 * DANCE_SHAPE_RADIUS) / DANCE_SHAPE_NUM_POINTS - DANCE_SHAPE_RADIUS;
	}
}

void MakeShape::MakeShapeLineHorizontal(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = i * (2 * DANCE_SHAPE_RADIUS) / DANCE_SHAPE_NUM_POINTS - DANCE_SHAPE_RADIUS;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeNonCentredHorizontalLine(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = i * (DANCE_SHAPE_RADIUS - 0x2000) / DANCE_SHAPE_NUM_POINTS + 0x2000;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeRandomScatter(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		float random = GAME_FLOAT_RAND(280, DANCE_SHAPE_RADIUS);
		float distance = random;
		float angle = GAME_FLOAT_RAND(281, TWO_PI);
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * distance);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * distance);
	}
}

void MakeShape::MakeShapeLineDiagonal(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = (i - 128) * 1023;
		DanceShapePoints[shape][i].z = (i - 128) * 1023;
	}
}

void MakeShape::MakeShapeLineAntiDiagonal(unsigned long shape)
{
	uint32_t reverse = DANCE_SHAPE_NUM_POINTS;
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = (reverse - 128) * 1023;
		DanceShapePoints[shape][i].z = (i - 128) * 1023;
		reverse--;
	}
}

void MakeShape::MakeShapeLoop(unsigned long shape)
{
	uint32_t i;
	for (i = 0; i < 128; i++)
	{
		DanceShapePoints[shape][i].x = (int32_t)(sin(i * 2 * DANCE_SHAPE_PI / 128) * 65535.0);
		DanceShapePoints[shape][i].z = (int32_t)((i - 64) * 255) / 2;
	}
	for (i = 128; i < 256; i++)
	{
		DanceShapePoints[shape][i].x = (int32_t)(sin((i - 128) * 2 * DANCE_SHAPE_PI / 128) * -65535.0);
		DanceShapePoints[shape][i].z = (int32_t)((i - 192) * 255) / 2;
	}
}

void MakeShape::MakeShapePoint(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = 0;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeTriangle(unsigned long shape)
{
	double cosine = cos(DANCE_SHAPE_PI / 6);
	JustXZ left;
	left.x = -65535;
	left.z = 0;
	JustXZ top;
	top.x = (int32_t)(sin(DANCE_SHAPE_PI / 6) * 65535.0);
	top.z = (int32_t)(cosine * -65535.0);
	JustXZ bottom;
	bottom.x = (int32_t)(sin(DANCE_SHAPE_PI / 6) * 65535.0);
	bottom.z = (int32_t)(cosine * 65535.0);

	uint32_t i;
	for (i = 0; i < 85; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(left, bottom, i, 85);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
	for (i = 85; i < 170; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(bottom, top, i - 85, 85);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
	for (i = 170; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(top, left, i - 170, 85);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
}

void MakeShape::MakeShapeHeart(unsigned long shape)
{
	uint32_t i;
	for (i = 0; i < 42; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / 85 - DANCE_SHAPE_PI / 2;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * -32767.0);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * 32767.0 - 32767.0);
	}
	for (i = 42; i < 85; i++)
	{
		double angle = (i - 42) * 2 * DANCE_SHAPE_PI / 85 - DANCE_SHAPE_PI / 2;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * -32767.0);
		DanceShapePoints[shape][i].z = (int32_t)((sin(angle) + 1.0) * 32767.0);
	}

	JustXZ top;
	top.x = 0;
	top.z = -65534;
	JustXZ bottom;
	bottom.x = 0;
	bottom.z = 65534;
	JustXZ tip;
	tip.x = 131068;
	tip.z = 0;
	for (i = 85; i < 170; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(bottom, tip, i - 85, 85);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
	for (i = 170; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(tip, top, i - 170, 85);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
}

void MakeShape::MakeShapeOctagon(unsigned long shape)
{
	JustXZ   corners[8];
	uint32_t i;
	uint32_t j;
	for (i = 0; i < 8; i++)
	{
		double angle = i * 45 * 2 * DANCE_SHAPE_PI / 360;
		corners[i].x = (int32_t)(cos(angle) * 65535.0);
		corners[i].z = (int32_t)(sin(angle) * 65535.0);
	}
	for (i = 0; i < 8; i++)
	{
		JustXZ from = corners[i];
		JustXZ to;
		if (i < 7)
		{
			to = corners[i + 1];
		}
		else
		{
			to = corners[0];
		}
		for (j = i * DANCE_SHAPE_NUM_POINTS / 8; j < (i + 1) * DANCE_SHAPE_NUM_POINTS / 8; j++)
		{
			JustXZ point = GGame::g_game->data.CalculatePointOnLine(from, to, j - i * DANCE_SHAPE_NUM_POINTS / 8, 32);
			DanceShapePoints[shape][j].x = point.x;
			DanceShapePoints[shape][j].z = point.z;
		}
	}
}

void MakeShape::LoadShape(unsigned long shape) {}

void GData::LoadShape(const char* name, unsigned long shape)
{
	char path[DANCE_SHAPE_PATH_LENGTH];
	sprintf(path, ".\\data\\%s.dan", name);
	LHReleasedOSFile file;
	file.Open(path, LH_FILE_READ_ONLY);
	uint32_t numPoints;
	file.Read(&numPoints, sizeof(numPoints), NULL);
	for (uint32_t i = 0; i < numPoints; i++)
	{
		file.Read(&DanceShapePoints[shape][i].x, sizeof(DanceShapePoints[shape][i].x), NULL);
		file.Read(&DanceShapePoints[shape][i].z, sizeof(DanceShapePoints[shape][i].z), NULL);
	}
	file.Close();
}

JustXZ GData::CalculatePointOnLine(JustXZ& from, JustXZ& to, int step, int num_steps)
{
	double dirX = to.x - from.x;
	double dirZ = to.z - from.z;
	double angle = atan2(dirX, dirZ);
	double dx = from.x - to.x;
	double dz = from.z - to.z;
	double distance = sqrt(dz * dz + dx * dx);
	JustXZ point;
	point.x = (int32_t)(sin(angle) * step * distance / num_steps + from.x);
	point.z = (int32_t)(cos(angle) * step * distance / num_steps + from.z);
	return point;
}
