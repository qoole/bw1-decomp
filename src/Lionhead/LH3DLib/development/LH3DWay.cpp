#include "LH3DWay.h"

#include "LH3DMath.h"
#include "LH3DMem.h"

static LHPoint* g_tangents;

static void SetTangent(long index, LHPoint* tangent);
static void FreeTangents();

LH3DColor LH3DWay::g_color =
	LH3DColor(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_OPAQUE);

LH3DWay* LH3DWay::Create(long num_points)
{
	long tangentsSize = num_points * sizeof(LHPoint) * 2;
	long pointsSize = num_points * sizeof(LHPoint);
	long size = sizeof(LH3DWay) + num_points * sizeof(float) + num_points * sizeof(float) + tangentsSize + pointsSize;
	LH3DWay* way = (LH3DWay*)LH3DMem::AllocClear(size);
	char*    data = (char*)(way + 1);
	way->Points = (LHPoint*)data;
	data += pointsSize;
	way->Segments = (Segment*)data;
	data += tangentsSize;
	way->field_0x1c = (float*)data;
	data += num_points * sizeof(float);
	way->Speeds = (float*)data;
	way->Size = size;
	way->NumPoints = num_points;
	way->field_0x8 = 0.26f;
	way->field_0xc = 1.0f;
	for (long i = 0; i < num_points; i++)
	{
		way->Speeds[i] = 10.0f;
	}
	return way;
}

void LH3DWay::Release()
{
	Points = NULL;
	Segments = NULL;
	field_0x1c = NULL;
	Speeds = NULL;
	LH3DMem::Free(this);
}

void LH3DWay::SetPointIndexed(long index, LHPoint* point)
{
	if (index < 0 || index >= NumPoints)
	{
		index = 0;
	}
	Points[index] = *point;
}

void LH3DWay::GetDirection(long index, LHPoint* direction)
{
	if (index < 0 || index >= NumPoints)
	{
		index = 0;
	}
	direction->Set(Points[index + 1]);
	direction->Sub(Points[index]);
	direction->SetLength(GetSegmentLength(index));
}

void LH3DWay::FinishSetup()
{
	AllocTangents();
	long    i;
	LHPoint tangent;
	GetDirection(0, &tangent);
	tangent *= InverseSquareRoot(tangent.GetNormeSq());
	SetTangent(0, &tangent);
	GetDirection(NumPoints - 2, &tangent);
	tangent *= InverseSquareRoot(tangent.GetNormeSq());
	SetTangent(NumPoints - 1, &tangent);
	for (i = 0; i < NumPoints - 2; i++)
	{
		LHPoint previous;
		LHPoint next;
		GetDirection(i, &previous);
		GetDirection(i + 1, &next);
		previous += next;
		previous *= InverseSquareRoot(previous.GetNormeSq());
		SetTangent(i + 1, &previous);
	}
	for (i = 0; i < NumPoints - 1; i++)
	{
		Segment* segment = &Segments[i];
		float    length = GetSegmentLength(i);
		LHPoint  startTangent = g_tangents[i];
		segment->In = Points[i];
		startTangent *= length * field_0x8;
		segment->In += startTangent;
		LHPoint endTangent = g_tangents[i + 1];
		segment->Out = Points[i + 1];
		endTangent *= length * field_0x8;
		segment->Out -= endTangent;
	}
	field_0x1c[0] = 0.0f;
	field_0xc = 0.0f;
	for (i = 0; i < NumPoints - 1; i++)
	{
		field_0x1c[i + 1] = GetSegmentLength(i) * 2000.0f / (Speeds[i] + Speeds[i + 1]) + field_0x1c[i];
		field_0xc += GetSegmentLength(i);
	}
	NumFrames = (long)field_0x1c[NumPoints - 1];
	FreeTangents();
}

float LH3DWay::GetSegmentLength(long index)
{
	LHPoint end = Points[index + 1];
	LHPoint start = Points[index];
	end.Sub(start);
	return end.GetNorme();
}

static void SetTangent(long index, LHPoint* tangent)
{
	g_tangents[index] = *tangent;
}

void LH3DWay::AllocTangents()
{
	if (g_tangents != NULL)
	{
		LH3DMem::Free(g_tangents);
	}
	g_tangents = (LHPoint*)LH3DMem::AllocClear(NumPoints * sizeof(LHPoint));
}

static void FreeTangents()
{
	if (g_tangents != NULL)
	{
		LH3DMem::Free(g_tangents);
		g_tangents = NULL;
	}
}

LH3DWay::Segment* LH3DWay::GetSegment(long index)
{
	return &Segments[index];
}

LH3DWay::Curve::Curve(LHPoint start, LHPoint start_tangent, LHPoint end_tangent, LHPoint end)
{
	Start = start;
	StartTangent = start_tangent;
	EndTangent = end_tangent;
	End = end;
}

void LH3DWay::GetPosAtSegment(long segment, float t, LHPoint* point)
{
	Curve curve(Points[segment], GetSegment(segment)->In, GetSegment(segment)->Out, Points[segment + 1]);
	float u = 1.0f - t;
	float u2 = u * u;
	float t2 = t * t;
	float u3 = u * u2;
	float c1 = u2 * t * 3.0f;
	float c2 = u * t2 * 3.0f;
	float t3 = t2 * t;
	point->x = curve.Start.x * u3 + curve.StartTangent.x * c1 + curve.EndTangent.x * c2 + curve.End.x * t3;
	point->y = curve.Start.y * u3 + curve.StartTangent.y * c1 + curve.EndTangent.y * c2 + curve.End.y * t3;
	point->z = curve.Start.z * u3 + curve.StartTangent.z * c1 + curve.EndTangent.z * c2 + curve.End.z * t3;
}

void LH3DWay::AdjustPtr()
{
	Points = (LHPoint*)(this + 1);
	Segments = (Segment*)(Points + NumPoints);
	field_0x1c = (float*)(Segments + NumPoints);
	Speeds = field_0x1c + NumPoints;
	field_0xc = 0.0f;
	for (long i = 0; i < NumPoints - 1; i++)
	{
		if (field_0x1c[i] != field_0x1c[i + 1])
		{
			float speed = Speeds[i];
			float start = field_0x1c[i] / 1000.0f;
			float delta = field_0x1c[i + 1] / 1000.0f - start;
			float slope = (Speeds[i + 1] - speed) / delta;
			float base = speed - slope * start;
			field_0xc += (base + slope * 0.5f) * delta;
		}
	}
	if (field_0xc == 0.0f)
	{
		field_0xc = 0.1f;
	}
}
