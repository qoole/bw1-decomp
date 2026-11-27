#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DVertex.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include "GJBaseUtils.h"
#include "GJUtils.h"
#include "MapCoords.h"
#include "PlayerSymbol.h"
#include "Rand.h"

struct PlayerSymbolMaterialSet
{
	LH3DMaterial* Additive;       /* 0x0 */
	LH3DMaterial* Multiplicative; /* 0x4 */
};

static PlayerSymbolMaterialSet PlayerSymbolMaterials = {NULL, NULL};

// BW1W120 005900f0 BW1M119 null
void spline(const GJArray<float>& x, const GJArray<float>& y, long n, float yp1, float ypn, GJArray<float>* y2);
// BW1W120 005902f0 BW1M119 null
void splint(const GJArray<float>& xa, const GJArray<float>& ya, const GJArray<float>& y2a, long n, float x, float* y);

float GJUtils::Spline(float t, int count, float* keys)
{
	int   spanCount = count - 3;
	float x = boundf(0.0f, t, 1.0f) * spanCount;
	int   span = (int)x;
	if (span >= spanCount)
	{
		span = spanCount - 1;
	}
	x -= span;
	float* k = &keys[span];
	float  k0 = k[0];
	float  k1 = k[1];
	float  k2 = k[2];
	float  k3 = k[3];

	float c3 = 0.5f * k3 - 1.5f * k2 + 1.5f * k1 - 0.5f * k0;
	float c2 = 2.0f * k2 - 0.5f * k3 - 2.5f * k1 + k0;
	float c1 = 0.5f * k2 - 0.5f * k0;
	float c0 = k1;
	return ((c3 * x + c2) * x + c1) * x + c0;
}

void spline(const GJArray<float>& x, const GJArray<float>& y, long n, float yp1, float ypn, GJArray<float>* y2)
{
	GJArray<float> u;
	u.SetSize(n - 1);

	if (yp1 > 0.99e30)
	{
		u.Entry(0) = 0.0f;
		y2->Entry(0) = 0.0f;
	}
	else
	{
		y2->Entry(0) = -0.5f;
		u.Entry(0) = (3.0f / (x.Entry(1) - x.Entry(0))) * ((y.Entry(1) - y.Entry(0)) / (x.Entry(1) - x.Entry(0)) - yp1);
	}

	for (long i = 1; i < n - 1; i++)
	{
		float sig = (x.Entry(i) - x.Entry(i - 1)) / (x.Entry(i + 1) - x.Entry(i - 1));
		float p = sig * y2->Entry(i - 1) + 2.0f;
		y2->Entry(i) = (sig - 1.0f) / p;
		u.Entry(i) = (y.Entry(i + 1) - y.Entry(i)) / (x.Entry(i + 1) - x.Entry(i)) -
		             (y.Entry(i) - y.Entry(i - 1)) / (x.Entry(i) - x.Entry(i - 1));
		u.Entry(i) = (6.0f * u.Entry(i) / (x.Entry(i + 1) - x.Entry(i - 1)) - sig * u.Entry(i - 1)) / p;
	}

	float qn;
	float un;
	if (ypn > 0.99e30)
	{
		qn = un = 0.0f;
	}
	else
	{
		qn = 0.5f;
		un = (3.0f / (x.Entry(n - 1) - x.Entry(n - 2))) *
		     (ypn - (y.Entry(n - 1) - y.Entry(n - 2)) / (x.Entry(n - 1) - x.Entry(n - 2)));
	}
	y2->Entry(n - 1) = (un - qn * u.Entry(n - 2)) / (qn * y2->Entry(n - 2) + 1.0f);

	for (long k = n - 2; k >= 0; k--)
	{
		y2->Entry(k) = y2->Entry(k) * y2->Entry(k + 1) + u.Entry(k);
	}
}

void splint(const GJArray<float>& xa, const GJArray<float>& ya, const GJArray<float>& y2a, long n, float x, float* y)
{
	long klo = 0;
	long khi = n - 1;
	while (khi - klo > 1)
	{
		long k = (khi + klo) / 2;
		if (xa.Entry(k) > x)
		{
			khi = k;
		}
		else
		{
			klo = k;
		}
	}

	float h = xa.Entry(khi) - xa.Entry(klo);
	if (h == 0.0)
	{
		return;
	}
	float a = (xa.Entry(khi) - x) / h;
	float b = (x - xa.Entry(klo)) / h;
	*y = a * ya.Entry(klo) + b * ya.Entry(khi) +
	     ((a * a * a - a) * y2a.Entry(klo) + (b * b * b - b) * y2a.Entry(khi)) * (h * h) * (1.0f / 6.0f);
}

void GJUtils::Linterp(const MapCoords& from, const MapCoords& to, float t, MapCoords* result)
{
	result->x = from.x + FloatToInt((long)(to.x - from.x) * t);
	result->z = from.z + FloatToInt((long)(to.z - from.z) * t);
	result->altitude = (to.altitude - from.altitude) * t + from.altitude;
}

LH3DMaterial* GlobalTextures2::GetPlayerSymbolMaterial()
{
	if (!PlayerSymbolMaterials.Additive)
	{
		PlayerSymbolMaterials.Additive = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, PlayerSymbol::SymbolTexture);
	}
	return PlayerSymbolMaterials.Additive;
}

LH3DMaterial* GlobalTextures2::GetPlayerSymbolMaterialMultiplicative()
{
	if (!PlayerSymbolMaterials.Multiplicative)
	{
		PlayerSymbolMaterials.Multiplicative = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, PlayerSymbol::SymbolTexture);
	}
	return PlayerSymbolMaterials.Multiplicative;
}

void GJUtils::GetRandomLocalSurfacePos(LH3DMesh* mesh, LHPoint* pos, LHPoint* normal)
{
	if (mesh)
	{
		LH3DVertex a;
		LH3DVertex b;
		LH3DVertex c;
		long       count = mesh->GetTriangleCountDrawable();
		mesh->GetTriangleDrawable(GRand::LocalRand(count), &a, &b, &c);

		float u = GRand::LocalFloatRand(1.0f);
		float v = GRand::LocalFloatRand(1.0f);
		if (v + u > 1.0f)
		{
			u = 1.0f - u;
			v = 1.0f - v;
		}
		if (normal)
		{
			*normal = a.normal + (b.normal - a.normal) * u + (c.normal - a.normal) * v;
		}
		*pos = a.position + (b.position - a.position) * u + (c.position - a.position) * v;
	}
}

void GJUtils::GetRandomSurfacePos(LH3DMesh* mesh, LHMatrix& matrix, LHPoint* pos, LHPoint* normal)
{
	GetRandomLocalSurfacePos(mesh, pos, normal);
	float x = pos->x;
	float y = pos->y;
	float z = pos->z;
	pos->x = x * matrix._11 + y * matrix._21 + z * matrix._31 + matrix._41;
	pos->y = x * matrix._12 + y * matrix._22 + z * matrix._32 + matrix._42;
	pos->z = x * matrix._13 + y * matrix._23 + z * matrix._33 + matrix._43;
	if (normal)
	{
		float nx = normal->x;
		float ny = normal->y;
		float nz = normal->z;
		normal->x = nx * matrix._11 + ny * matrix._21 + nz * matrix._31;
		normal->y = nx * matrix._12 + ny * matrix._22 + nz * matrix._32;
		normal->z = nx * matrix._13 + ny * matrix._23 + nz * matrix._33;
		*normal *= InverseSquareRoot(normal->GetNorm());
	}
}
