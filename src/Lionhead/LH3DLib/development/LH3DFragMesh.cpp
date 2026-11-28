#include <Black/ViscousLiquid.h>

#include <math.h>   /* For fabs */
#include <string.h> /* For memcpy */

#include "LH3DIsland.h"    /* For LH3DIsland */
#include "LH3DMapCoords.h" /* For LH3DMapCoords */
#include "LH3DMesh.h"      /* For LH3DMesh */
#include "LH3DObject.h"    /* For LH3DObject */
#include "LH3DPrimitive.h" /* For LH3DPrimitive */
#include "LH3DSubMesh.h"   /* For LH3DSubMesh */
#include "LH3DTriangle.h"  /* For LH3DTriangle */
#include "LH3DVertex.h"    /* For LH3DVertex */
#include "LHMatrix.h"      /* For LHMatrix */
#include "LHPoint.h"       /* For LHPoint */

#define FRAG_VERTEX_EPSILON 0.01f

static bool32_t g_object_morphs_with_land;

void FragMesh::SetToZero()
{
	FractionRemaining = 0.0f;
	Color = -1;
	Specular = 0;
	SnowLevel = 0;
	field_0x24 = 0;
	field_0x20 = 0;
}

FragMesh::FragMesh(LH3DObject* object)
{
	FractionRemaining = 1.0f;
	SnowLevel = object->SnowLevel;
	LHMatrix matrix;
	matrix.Set(object->matrix);
	LastHitter = NULL;
	int i;
	int j;
	int submesh_count = object->GetMesh()->SubmeshCount;
	count = 0;
	LH3DSubMesh** submeshes = object->GetMesh()->submeshes;
	for (i = 0; i < submesh_count; i++)
	{
		LH3DSubMesh* submesh = submeshes[i];
		if ((submesh->GetLod() & 1) && submesh->GetStatus() == 0)
		{
			count += submesh->GetPrimitiveCount();
		}
	}
	primitives = new FragPrimitive*[count];
	field_0x8 = 0;
	g_object_morphs_with_land = object->IsStaticMorphable();
	int index = 0;
	submeshes = object->GetMesh()->submeshes;
	for (i = 0; i < submesh_count; i++)
	{
		LH3DSubMesh* submesh = submeshes[i];
		if ((submesh->GetLod() & 1) && submesh->GetStatus() == 0)
		{
			LH3DPrimitive** list = submesh->GetListPtrPrimitive();
			int             n = submesh->GetPrimitiveCount();
			for (j = 0; j < n; j++)
			{
				primitives[index] = new FragPrimitive(list[j], &matrix, i, j);
				field_0x8 += primitives[index]->TriangleCount;
				index++;
			}
		}
	}
}

FragMesh::~FragMesh()
{
	for (int i = 0; i < count; i++)
	{
		if (primitives[i])
		{
			delete primitives[i];
		}
	}
	delete[] primitives;
}

static bool32_t EdgeLiesOnTriangle(FragVertex* a, FragVertex* b, FragTriangle* triangle)
{
	int         i;
	int         matches = 0;
	FragVertex* vertex = triangle->vertices;
	for (i = 0; i < 3; i++, vertex++)
	{
		matches += fabs(a->Position.x - vertex->Position.x) < FRAG_VERTEX_EPSILON &&
		           fabs(a->Position.y - vertex->Position.y) < FRAG_VERTEX_EPSILON &&
		           fabs(a->Position.z - vertex->Position.z) < FRAG_VERTEX_EPSILON;
	}
	if (matches == 0)
	{
		return false;
	}
	vertex = triangle->vertices;
	for (i = 0; i < 3; i++, vertex++)
	{
		matches += fabs(b->Position.x - vertex->Position.x) < FRAG_VERTEX_EPSILON &&
		           fabs(b->Position.y - vertex->Position.y) < FRAG_VERTEX_EPSILON &&
		           fabs(b->Position.z - vertex->Position.z) < FRAG_VERTEX_EPSILON;
	}
	return matches == 2;
}

float FragMesh::WorkOutFractionRemaining()
{
	int i;
	int j;
	int remaining = 0;
	for (i = 0; i < count; i++)
	{
		FragTriangle* triangles = primitives[i]->triangle;
		for (j = 0; j < primitives[i]->TriangleCount; j++)
		{
			if (triangles[j].Level == triangles[j].LevelMax)
			{
				remaining++;
			}
		}
	}
	float fraction = (float)remaining / field_0x8;
	if (fraction < 0.0f)
	{
		return 0.0f;
	}
	if (fraction > 1.0f)
	{
		return 1.0f;
	}
	FractionRemaining = fraction;
	return fraction;
}

static inline void SetFragVertex(FragVertex* vertex, LH3DVertex* source, LHMatrix* matrix)
{
	vertex->Position.x = matrix->m[0] * source->position.x + matrix->m[3] * source->position.y +
	                     matrix->m[6] * source->position.z + matrix->m[9];
	vertex->Position.y = matrix->m[1] * source->position.x + matrix->m[4] * source->position.y +
	                     matrix->m[7] * source->position.z + matrix->m[10];
	vertex->Position.z = matrix->m[2] * source->position.x + matrix->m[5] * source->position.y +
	                     matrix->m[8] * source->position.z + matrix->m[11];
	vertex->U = source->uv.x;
	vertex->V = source->uv.y;
}

FragPrimitive::FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, int submesh_index, int primitive_index)
{
	int i;
	int k;
	int n = primitive->NumTriangles;
	TriangleCount = n;
	triangle = new FragTriangle[n];
	SubmeshIndex = submesh_index;
	PrimitiveIndex = primitive_index;
	Lh3dPrimitive = primitive;
	LH3DVertex*   vertices = primitive->Vertices;
	LH3DTriangle* triangles = primitive->Triangles;
	float         base_height = LH3DIsland::GetAltitude(matrix->GetPos());
	for (i = 0; i < TriangleCount; i++)
	{
		FragTriangle* fragment = &triangle[i];
		fragment->Level = 2;
		SetFragVertex(&fragment->vertices[0], &vertices[triangles[i].A], matrix);
		SetFragVertex(&fragment->vertices[1], &vertices[triangles[i].B], matrix);
		SetFragVertex(&fragment->vertices[2], &vertices[triangles[i].C], matrix);
		if (g_object_morphs_with_land)
		{
			for (k = 0; k < 3; k++)
			{
				LHPoint* position = &fragment->vertices[k].Position;
				position->y = position->y - (base_height - LH3DIsland::GetAltitude(*position));
			}
		}
		float shortest = 1000000.0f;
		for (k = 0; k < 3; k++)
		{
			LHPoint* from = &fragment->vertices[k].Position;
			LHPoint* to = &fragment->vertices[(k + 1) % 3].Position;
			float    dx = from->x - to->x;
			float    dy = from->y - to->y;
			float    dz = from->z - to->z;
			float    length = dx * dx + dy * dy + dz * dz;
			if (length < shortest)
			{
				shortest = length;
			}
		}
		if (shortest > 32.0f)
		{
			fragment->Level = 3;
		}
		else if (shortest > 8.0f)
		{
			fragment->Level = 2;
		}
		else if (shortest > 2.0f)
		{
			fragment->Level = 1;
		}
		else
		{
			fragment->Level = 0;
		}
		fragment->LevelMax = fragment->Level;
		fragment->Neighbours[0] = -1;
		fragment->Neighbours[1] = -1;
		fragment->Neighbours[2] = -1;
	}
}

static bool TrianglesShareVertices(FragTriangle* a, FragTriangle* b)
{
	int         i;
	int         j;
	int         matches = 0;
	FragVertex* vertex_a = a->vertices;
	for (i = 0; i < 3; i++, vertex_a++)
	{
		FragVertex* vertex_b = b->vertices;
		for (j = 0; j < 3; j++, vertex_b++)
		{
			matches += fabs(vertex_a->Position.x - vertex_b->Position.x) < FRAG_VERTEX_EPSILON &&
			           fabs(vertex_a->Position.y - vertex_b->Position.y) < FRAG_VERTEX_EPSILON &&
			           fabs(vertex_a->Position.z - vertex_b->Position.z) < FRAG_VERTEX_EPSILON;
		}
	}
	return matches > 1;
}

void FragTriangle::Split(FragTriangle* pieces)
{
	int   longest = 2;
	float length = (vertices[2].Position - vertices[0].Position).GetNorm();
	float next = (vertices[0].Position - vertices[1].Position).GetNorm();
	if (next > length)
	{
		longest = 0;
		length = next;
	}
	if ((vertices[1].Position - vertices[2].Position).GetNorm() > length)
	{
		longest = 1;
	}
	pieces[1].field_0x4c = -1;
	pieces[0].field_0x4c = -1;
	int         first = (longest + 1) % 3;
	int         second = (first + 1) % 3;
	FragVertex* start = &vertices[longest];
	FragVertex* middle = &vertices[first];
	FragVertex* end = &vertices[second];
	FragVertex  centre;
	LHPoint     sum = middle->Position + start->Position;
	centre.U = (middle->U + start->U) * 0.5f;
	centre.V = (middle->V + start->V) * 0.5f;
	centre.Position = sum * 0.5f;
	pieces[0].Level = Level - 1;
	pieces[0].LevelMax = LevelMax - 1;
	pieces[0].vertices[0] = *start;
	pieces[0].Neighbours[0] = Neighbours[longest];
	pieces[0].vertices[1] = centre;
	pieces[0].Neighbours[1] = -1;
	pieces[0].vertices[2] = *end;
	pieces[0].Neighbours[2] = Neighbours[second];
	pieces[1].Level = Level - 1;
	pieces[1].LevelMax = LevelMax - 1;
	pieces[1].vertices[0] = centre;
	pieces[1].Neighbours[0] = Neighbours[longest];
	pieces[1].vertices[1] = *middle;
	pieces[1].Neighbours[1] = Neighbours[first];
	pieces[1].vertices[2] = *end;
	pieces[1].Neighbours[2] = -1;
}

FragPrimitive::~FragPrimitive()
{
	delete[] triangle;
}

void FragMesh::Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object)
{
	FragPrimitive*  fragments[256];
	int             i;
	int             total = 0;
	FragPrimitive** list = primitives;
	for (i = 0; i < count; i++)
	{
		total += (*list)->Impact(pos, velocity, radius, &fragments[total], object);
		FragPrimitive* old = *list;
		if (old)
		{
			delete old;
		}
		list++;
	}
	delete primitives;
	count = total;
	primitives = new FragPrimitive*[total];
	memcpy(primitives, fragments, count * sizeof(FragPrimitive*));
	LHPoint origin(0.0f, 0.0f, 0.0f);
	SplitUnconnectedGroups(true, object, origin);
}

void FragMesh::MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts)
{
	int             i;
	int             j;
	FragPrimitive** list = primitives;
	for (i = 0; i < count; i++)
	{
		FragPrimitive* primitive = *list;
		FragTriangle*  other = primitive->triangle;
		for (j = 0; j < primitive->TriangleCount; j++)
		{
			if (other->Group == -1 && TrianglesShareVertices(triangle, other))
			{
				other->Group = group;
				counts[group]++;
				MarkTrianglesNeighbours(other, group, counts);
			}
			other++;
		}
		list++;
	}
}

void FragPrimitive::FixAttachedEdges()
{
	int i;
	int j;
	int k;
	for (i = 0; i < TriangleCount; i++)
	{
		for (k = 0; k < 3; k++)
		{
			triangle[i].Neighbours[k] = -1;
		}
	}
	FragTriangle* current = triangle;
	for (i = 0; i < TriangleCount; i++)
	{
		FragTriangle* other = triangle;
		for (j = 0; j < TriangleCount; j++)
		{
			if (j != i)
			{
				if (EdgeLiesOnTriangle(&current->vertices[0], &current->vertices[1], other))
				{
					current->Neighbours[0] = j;
				}
				if (EdgeLiesOnTriangle(&current->vertices[1], &current->vertices[2], other))
				{
					current->Neighbours[1] = j;
				}
				if (EdgeLiesOnTriangle(&current->vertices[2], &current->vertices[0], other))
				{
					current->Neighbours[2] = j;
				}
			}
			other++;
		}
		current++;
	}
}

FragPrimitive::FragPrimitive(FragTriangle* triangles, long triangle_count, LH3DMaterial* material, long submesh_index,
                             long primitive_index)
{
	SubmeshIndex = submesh_index;
	PrimitiveIndex = primitive_index;
	TriangleCount = triangle_count;
	triangle = new FragTriangle[triangle_count];
	memcpy(triangle, triangles, triangle_count * sizeof(FragTriangle));
	Lh3dPrimitive = (LH3DPrimitive*)material;
}

int FragTriangle::CountVerticesNearLine(LHPoint* line_start, LHPoint* line_direction, float radius)
{
	int     i;
	int     count = 0;
	LHPoint direction(line_direction->x, line_direction->y, line_direction->z);
	direction.Normalise();
	for (i = 0; i < 3; i++)
	{
		LHPoint offset = vertices[i].Position - *line_start;
		float   along = direction * offset;
		LHPoint nearest = *line_start + direction * along;
		LHPoint gap = nearest - vertices[i].Position;
		float   distance = gap.GetNorme();
		if (distance < radius)
		{
			count++;
		}
	}
	return count;
}
