#include "ViscousLiquid.h"
#include "Fragment.h"

#include <string.h>  /* For memcpy */
#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>

#include "Abode.h"
#include "Game.h"
#include "GameOSFile.h"
#include "MobileStaticInfo.h"
#include "PhysicsObject.h"
#include "Reaction.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"

bool FragMesh::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (count == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)count);
	index = max(count - 1, index);
	index = min(0, index);
	return primitives[index]->GetRandomSurfacePos(pos, rand_func);
}

FragMesh::FragMesh(GameOSFile& file, LH3DMesh* mesh)
{
	LastHitter = NULL;
	file.ReadSafe(count);
	file.ReadSafe(field_0x8);
	file.ReadSafe(Color);
	file.ReadSafe(Specular);
	primitives = NEW(54) FragPrimitive* [count];
	for (int i = 0; i < count; i++)
	{
		primitives[i] = NEW(60) FragPrimitive(file, mesh);
	}
}

void FragMesh::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(count);
	file.WriteSafe(field_0x8);
	file.WriteSafe(Color);
	file.WriteSafe(Specular);
	for (int i = 0; i < count; i++)
	{
		primitives[i]->WriteToFile(file);
	}
}

FragPrimitive::FragPrimitive(GameOSFile& file, LH3DMesh* mesh)
{
	file.ReadSafe(TriangleCount);
	file.ReadSafe(SubmeshIndex);
	file.ReadSafe(PrimitiveIndex);
	Lh3dPrimitive = mesh->GetListPtrSubmesh()[SubmeshIndex]->GetListPtrPrimitive()[PrimitiveIndex];
	FragTriangle* current = NEW(91) FragTriangle[TriangleCount];
	triangle = current;
	uint32_t stored_count;
	file.ReadSafe(stored_count);
	for (uint32_t i = 0; i < stored_count; i++)
	{
		file.ReadIt(current[i]);
	}
}

FragVertex::FragVertex() {}

void FragPrimitive::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(TriangleCount);
	file.WriteSafe(SubmeshIndex);
	file.WriteSafe(PrimitiveIndex);
	uint32_t      stored_count = TriangleCount;
	FragTriangle* current = triangle;
	file.WriteSafe(stored_count);
	for (uint32_t i = 0; i < stored_count; i++)
	{
		file.WriteIt(current[i]);
		if (!GameOSFile::WriteEnabled)
		{
			break;
		}
	}
}

bool FragPrimitive::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (TriangleCount == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)TriangleCount);
	index = min(index, TriangleCount - 1);
	index = max(index, 0);
	FragTriangle* tri = &triangle[index];
	float         a = rand_func(1.0f);
	float         b = rand_func(1.0f);
	if (a + b > 1.0f)
	{
		a = 1.0f - a;
		b = 1.0f - b;
	}
	LHPoint edge1 = tri->vertices[1].Position - tri->vertices[0].Position;
	LHPoint edge2 = tri->vertices[2].Position - tri->vertices[0].Position;
	*pos = tri->vertices[0].Position + edge1 * a + edge2 * b;
	return true;
}

Fragment::Fragment() : frag_mesh(NULL), Lifetime(0), Area(0), Owner(NULL) {}

bool32_t Fragment::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t Fragment::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return false;
}

uint32_t Fragment::InterfaceValidToTap(GInterfaceStatus*)
{
	return 0;
}

bool32_t Fragment::CanBeThrownByPlayer()
{
	return false;
}

IMMERSION_EFFECT_TYPE Fragment::GetInHandImmersionTexture()
{
	return Object::GetInHandImmersionTexture();
}

uint32_t Fragment::GetSaveType()
{
	return GAME_THING_TYPE_FRAGMENT;
}

char* Fragment::GetDebugText()
{
	return "Fragment:";
}

Fragment::Fragment(const MapCoords& coords, FragMesh* mesh, GPlayer* player)
	: Rock(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_ROCK], NULL, player, 0.0f, 1.0f)
{
	Lifetime = mesh->primitives[0]->TriangleCount * 100;
	frag_mesh = mesh;
	Pos = coords;
	SetScale(1.0f);
	GGame::g_game->GameLists.fragments.Add(this);
}

void Fragment::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.fragments.Remove(this);
	if (frag_mesh)
	{
		delete frag_mesh;
	}
	frag_mesh = NULL;
	MobileStatic::ToBeDeleted(delete_now);
}

void Fragment::ProcessTimer()
{
	if (Owner && !Owner->IsAvailable())
	{
		Owner = NULL;
	}
	if (--Lifetime == 0)
	{
		ToBeDeleted(false);
	}
}

void Fragment::Draw()
{
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	if (frag_mesh)
	{
		frag_mesh->Draw(&matrix, matrix.GetPos());
	}
}

bool Fragment::InteractsWithPhysicsObjects()
{
	return false;
}

void Fragment::ReactToPhysicsImpact(PhysicsObject*, bool) {}

Object* Fragment::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_FLYING_OBJECT);
	Object* object = Fixed::EndPhysics(physics_object, insert_back_into_map);
	if (frag_mesh)
	{
		if (Area > 9.0f && Owner && Owner->IsAvailable() && ((Abode*)Owner)->DestructionMesh)
		{
			FragMesh*       destruction_mesh = ((Abode*)Owner)->DestructionMesh;
			int             old_count = destruction_mesh->count++;
			FragPrimitive** primitives = NEW(754) FragPrimitive * [destruction_mesh->count];
			primitives[old_count] = frag_mesh->primitives[0];
			FragTriangle* triangle = primitives[old_count]->triangle;
			for (int i = 0; i < primitives[old_count]->TriangleCount; i++, triangle++)
			{
				FragVertex* vertex = triangle->vertices;
				for (int j = 0; j < 3; j++, vertex++)
				{
					LHPoint point = vertex->Position;
					LHMATRIX_TRANSFORM_POINT(vertex->Position, point, physics_object->Physics.Matrix);
				}
			}
			memcpy(primitives, destruction_mesh->primitives, old_count * sizeof(FragPrimitive*));
			delete destruction_mesh->primitives;
			destruction_mesh->primitives = primitives;
			frag_mesh->count = 0;
			ToBeDeleted(false);
			return object;
		}
		Owner = NULL;
		if (frag_mesh)
		{
			frag_mesh->field_0x24 = 0;
		}
	}
	return object;
}

bool32_t Fragment::Save(GameOSFile& file)
{
	if (Rock::Save(file))
	{
		file.WriteSafe(Lifetime);
		file.WriteSafe((uint32_t&)MeshId);
		file.WritePtr(Owner);
		frag_mesh->WriteToFile(file);
		return true;
	}
	return false;
}

bool32_t Fragment::Load(GameOSFile& file)
{
	if (Rock::Load(file))
	{
		file.ReadSafe(Lifetime);
		file.ReadSafe((uint32_t&)MeshId);
		file.ReadPtr((GameThing**)&Owner);
		LH3DMesh* mesh = LH3DMesh::GetPackedMesh(MeshId);
		frag_mesh = NEW(813) FragMesh(file, mesh);
		return true;
	}
	return false;
}

void Fragment::ResolveLoad()
{
	Object::ResolveLoad();
}

SCRIPT_OBJECT_TYPE Fragment::GetScriptObjectType()
{
	return MobileStatic::GetScriptObjectType();
}

SOUND_COLLISION_TYPE Fragment::GetCollideSoundType()
{
	return SOUND_COLLISION_TYPE_BUSH;
}

bool32_t Fragment::ShouldFootpathsGoRound()
{
	return false;
}

bool32_t Fragment::CreatureMustAvoid(Creature* creature)
{
	if (!creature)
	{
		return false;
	}
	return IsOnFire();
}
