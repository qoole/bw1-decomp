#include "CellSize.h"

static float unused[2];

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include "Spinner.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>     /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For class LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>   /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For class LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>  /* For struct LH3DTexture */

#define SPINNER_MIN_PROGRESS   0.1f
#define SPINNER_FRAMES_PER_ROW 4
#define SPINNER_FRAME          3

Spinner::Spinner()
{
	StartTime = 0.0f;
	Duration = 1.0f;
	Texture = NULL;
	Sprite = NULL;
	Material = NULL;
	Angle = 0.0f;
	Active = false;
}

Spinner::~Spinner()
{
	Close();
	if (Texture != NULL)
	{
		Texture->Release();
	}
	Sprite = NULL;
	Material = NULL;
}

void Spinner::Draw()
{
	Angle = max(SPINNER_MIN_PROGRESS, GetProgress()) * TWO_PI;
	LH3DRender::SetMaterial(Material, 0);
	LH3DTech::UpdateCamera(LHPoint(0.0f, 0.0f, -10.0f), LHPoint(0.0f, 0.0f, 10.0f));
	Sprite->SetRotation(Angle);
	Sprite->Draw();
}

void Spinner::Init()
{
	if (Active)
	{
		Close();
	}
	Texture = LH3DTexture::Create("data\\Textures\\GatheringText.raw",
	                              LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	Material =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, Texture);
	Material->texture = Texture;
	Sprite = LH3DSprite::Create(1, true);
	Sprite->FramesPerRow = SPINNER_FRAMES_PER_ROW;
	Sprite->SetMaterial(Material);
	Sprite->SetFrame(SPINNER_FRAME);
	StartTime = timeGetTime() / 1000.0f;
	Sprite->pos.x = -10.0f;
	Sprite->pos.y = -9.0f;
	Sprite->pos.z = 10.0f;
}

void Spinner::Close()
{
	if (Sprite != NULL)
	{
		Sprite->Release();
		Sprite = NULL;
	}
	if (Material != NULL)
	{
		Material->texture = NULL;
		Material = NULL;
	}
	if (Texture != NULL)
	{
		Texture->Release();
		Texture = NULL;
	}
}
