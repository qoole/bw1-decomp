#include "GameTimeConstants.h"
#include "FallingSpell.h"

#include <math.h>    /* For cos, fabs, sin */
#include <windows.h> /* For min */

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>         /* For class LH3DAtmos */
#include <Lionhead/LH3DLib/development/LH3DCamera.h>        /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For angle_correct, QUARTER_PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For g_smoke_mat */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For class LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For class LH3DTech */
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>     /* For class LHVideoPlayer */
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>         /* For class LH_AudioSystem */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For class LH_SamplePlayOptions */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */
#include <chlasm/CreatureSpec.h>                            /* For C_MISC_SCRIPT2 */
#include <chlasm/LHKeyBoard.h>                              /* For enum LH_KEY */
#include <chlasm/LHSample.h>                                /* For enum LH_SAMPLE */
#include <chlasm/ScriptSfxEnum.h>                           /* For LH_SCRIPT_SAMPLE_SCREENRUMBLE */

#include "ColourConstants.h" /* For White */

#include "Audio.h"
#include "Creature.h"
#include "CreatureFalling.h"
#include "Game.h"
#include "GameVideo.h"
#include "Global.h"
#include "LightBurst.h"
#include "PSysHandFX.h"
#include "Rand.h"
#include "Smoke2.h"
#include "Temple.h"

// BW1W120 inlined
static float LightBurstU(float t);
// BW1W120 inlined
static float LightBurstV(float t);

static float LightBurstV(float t)
{
	float magnitude = fabs(t);
	return (magnitude - (int)magnitude) * 0.25f + 0.25f;
}

static float LightBurstU(float t)
{
	float magnitude = fabs(t);
	return (magnitude - (int)magnitude) * 0.25f + 0.5f;
}

void LightBurst::Init()
{
	for (int i = 0; i < LIGHT_BURST_RAY_COUNT; i++)
	{
		RayLengths[i] = GRand::LocalFloatRand(1.0f) + 0.5f;
		RayPhases[i] = Random(0.0f, TWO_PI);
		RaySpeeds[i] = Random(2.0f, 20.0f);
		if (Random(0.0f, 1.0f) < 0.5f)
		{
			RaySpeeds[i] = -RaySpeeds[i];
		}
		RayAmplitudes[i] = Random(-0.8f, 0.8f);
		if (GRand::LocalRand(16) < 2)
		{
			RayLengths[i] = RayLengths[i] * 1.4f;
		}
		if (GRand::LocalRand(16) < 1)
		{
			RayLengths[i] = RayLengths[i] * 0.71428573f;
		}
	}
}

void LightBurst::Draw(float x, float y, float depth, float length, float angle, float progress, const LH3DColor& color)
{
	LH3DColor edgeColor(color.GetColor() & LH3D_COLOR_ALPHA_MASK);
	LHCoord   centre((long)x, (long)y);
	LHPoint   centrePoint;
	LH3DTech::Get3DPointFromScreen(centre, centrePoint, depth);

	long*      indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
	LHPoint*   points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	LH3DColor* colors = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	float*     uvs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];

	float spread = progress * progress;
	float spreadAngle = spread * QUARTER_PI_F;
	float focus = 1.0f - spread;
	if (focus <= 0.0f)
	{
		focus = 0.0f;
	}
	else if (focus >= 1.0f)
	{
		focus = 1.0f;
	}
	float unfocus = 1.0f - focus;
	float tileV = angle * 0.4f;
	float tileV2 = tileV + 1.0f;

	for (int i = 0; i < LIGHT_BURST_RAY_COUNT; i++)
	{
		*indices++ = i * 2;
		*indices++ = i * 2 + 1;
		*indices++ = ((i + 1) & LIGHT_BURST_RAY_MASK) * 2 + 1;
		*points++ = centrePoint;

		int   ray = i & LIGHT_BURST_RAY_MASK;
		float radius = (sin(angle * RaySpeeds[ray] + RayPhases[ray]) * RayAmplitudes[ray] + RayLengths[ray]) * length;
		float wave = fabs(sin((i + 1) * spreadAngle));
		float rayLength = radius * unfocus + wave * wave * 4.0f * radius * focus;

		float   ang = (float)i * (TWO_PI / LIGHT_BURST_RAY_COUNT) + angle;
		LHCoord edge((long)(sin(ang) * rayLength + x), (long)(cos(ang) * rayLength + y));
		LH3DTech::Get3DPointFromScreen(edge, *points++, depth);

		float u = (float)i * 0.015625f;
		*colors++ = color;
		*colors++ = edgeColor;
		*uvs++ = LightBurstU(u);
		*uvs++ = LightBurstV(tileV);
		*uvs++ = LightBurstU(u);
		*uvs++ = LightBurstV(tileV2);
	}
	LH3DTech::Draw3DWorldTriangle(LIGHT_BURST_RAY_COUNT * 2, LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED],
	                              LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED], LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED],
	                              LIGHT_BURST_RAY_COUNT, LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED], LH3DAtmos::mat1,
	                              false);
}

// BW1W120 inlined
static int GetVideoTime()
{
	LHVideoPlayer* video = GGame::g_game->VideoPlayer;
	if (video->FrameRate <= 0)
	{
		video->FrameRate = VIDEO_DEFAULT_FRAME_RATE;
	}
	return GGame::g_game->VideoPlayer->CurrentFrame * 1000 / GGame::g_game->VideoPlayer->FrameRate;
}

class Rect;

// BW1W120 0054d920 BW1M119 015e1c00
void PlayFullScreenMovie(const char* path, const Rect& rect);

void FallingSpell::Init()
{
	if (Active)
	{
		Close();
	}
	uint32_t length;
	LHFileLength(FALLING_SPELL_CAMERA, &length);
	void* data = LH3DMem::Alloc(length);
	LHLoadData(FALLING_SPELL_CAMERA, data, length, NULL);
	Camera = LH3DCamera::Create(data, false);

	LHPoint          origin(0.0f, 0.0f, 0.0f);
	CreatureFalling* creature = NEW(148) CreatureFalling(
		*GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature()->GetCreature3D(), origin, NULL);
	Creature = creature;
	Creature->position = origin;
	Creature->Heading = angle_correct(0.0f);
	Creature->UpdateTime(1);
	VideoTime = 100;
	Creature->IsAnimationTimeModified = true;
	Creature->ResetLook();
	Creature->StartIndividualAction(C_MISC_SCRIPT2, 0);
	Creature->Glows = HandGlows::Create();
	Creature->Glows->Start(HAND_GLOW_TYPE_0);
	Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_0, 1.0f, 1.0f, 1.0f);
	Creature->Glows->Start(HAND_GLOW_TYPE_2);
	Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_2, 1.0f, 1.0f, 1.0f);

	PlayFullScreenMovie(FALLING_SPELL_MOVIE, *(const Rect*)NULL);
	EnterVideoSection();
	if (GGame::g_game->VideoPlayer)
	{
		LHPoint  position;
		LHPoint  focus;
		LHMatrix matrix;
		Camera->GetCamera(NULL, GetVideoTime(), &position, &focus, &matrix);
		position *= FALLING_SPELL_CAMERA_SCALE;
		focus *= FALLING_SPELL_CAMERA_SCALE;
		LH3DTech::UpdateCamera(position, focus, matrix);
		GGame::g_game->VideoFadeStartFrame = GGame::g_game->VideoEndFrame;
	}
	LeaveVideoSection();

	Active = true;
	SavedSun = LH3DTech::GetSun();
	SmokeSprites = LH3DSprite::Create(SMOKE_PARTICLE_COUNT, true);
	Smoke = NEW(190) Smoke2();
	SmokeActive = false;
	Stage = FALLING_SPELL_STAGE_INTRO;
	SoundStage = FALLING_SPELL_SOUND_STAGE_NONE;
	Burst = NEW(195) LightBurst();
	Burst->Init();
	GlowProgress = 0.0f;
	GlowSize = 1.0f;
	GlowAngle = 0.0f;
	LH3DRender::RegisterFinishFrameCallback(0, false, glowcb, this);
}

void __stdcall FallingSpell::glowcb(void* data)
{
	FallingSpell* spell = (FallingSpell*)data;
	if (spell)
	{
		spell->DrawGlow();
	}
}

void FallingSpell::Close()
{
	if (Active)
	{
		LH3DRender::RemoveFinishFrameCallback(glowcb, this);
		Active = false;
		delete Creature;
		Creature = NULL;
		Camera->Release();
		Camera = NULL;
		LH3DTech::SetSun(SavedSun);
		delete Smoke;
		SmokeSprites->Release();
		SmokeSprites = NULL;
		Smoke = NULL;
		delete Burst;
		Burst = NULL;
	}
}

void FallingSpell::DrawGlow()
{
	if (Stage < FALLING_SPELL_STAGE_BLAST)
	{
		return;
	}
	float   deltaTime = LH3DTech::g_delta_time * 0.001f;
	LHPoint anus = *Creature->GetAnusPos();
	LHPoint lip;
	Creature->GetLipPoint(&lip);
	LHPoint mouth = (anus + lip) * 0.5f;
	int     x;
	int     y;
	if (LH3DTech::ProjectPoint(&mouth, &x, &y))
	{
		float step = deltaTime * 0.7f;
		GlowAngle += step * 0.1f;
		int alpha = (int)(GlowAngle * 255.0f);
		if (alpha > 255)
		{
			alpha = 255;
		}
		GlowProgress += step * 0.25f;
		if (GlowProgress > 0.5f)
		{
			GlowSize += step * 5.0f;
		}
		float     depth = LH3DTech::GetNearClipping() * 1.1f;
		LH3DColor color;
		color.b = 0x40;
		color.g = 0xff;
		color.r = 0x20;
		color.a = (uint8_t)alpha;
		Burst->Draw((float)x, (float)y, depth, GlowSize * GlowSize * GlowSize * 10.0f, GlowAngle, GlowProgress, color);
		color.b = 0xff;
		color.g = 0x40;
		color.r = 0xff;
		color.a = (uint8_t)alpha;
		Burst->Draw((float)x, (float)y, depth, GlowSize * 25.0f, -GlowAngle, GlowProgress, color);
		color.b = 0xff;
		color.g = 0x80;
		color.r = 0x40;
		color.a = (uint8_t)alpha;
		Burst->Draw((float)x, (float)y, depth, GlowSize * 50.0f, GlowAngle * -2.0f, GlowProgress, color);
		color.b = 0x40;
		color.g = 0x40;
		color.r = 0xff;
		color.a = (uint8_t)alpha;
		Burst->Draw((float)x, (float)y, depth, GlowSize * GlowSize * 75.0f, GlowAngle + GlowAngle, GlowProgress, color);
	}
}

void FallingSpell::Draw()
{
	if (!Active)
	{
		return;
	}
	EnterVideoSection();
	if (GGame::g_game->VideoPlayer)
	{
		if (LHSys::GetKeyboard().IsKeyDown(KB_1))
		{
			Creature->Heading = angle_correct(0.0f);
		}
		if (LHSys::GetKeyboard().IsKeyDown(KB_2))
		{
			Creature->Heading = angle_correct(HALF_PI_F);
		}
		if (LHSys::GetKeyboard().IsKeyDown(KB_3))
		{
			Creature->Heading = angle_correct(PI_F);
		}
		if (LHSys::GetKeyboard().IsKeyDown(KB_4))
		{
			Creature->Heading = angle_correct(PI_F * 1.5f);
		}
		LH3DTech::SetSun(LHPoint(0.0f, 0.0f, FALLING_SPELL_SUN_DISTANCE));
		LHVideoPlayer::thedraw(NULL);
		Creature->PrepareForDrawing();
		int time = GetVideoTime();
		if (time < FALLING_SPELL_CREATURE_UNFADED_START || time > FALLING_SPELL_CREATURE_UNFADED_END)
		{
			int fade;
			if (time < 19450)
			{
				fade = time * 255 / 19450;
			}
			else if (time < 27350)
			{
				fade = (time - 19450) * 255 / 7900;
			}
			else
			{
				fade = 0;
			}
			if (fade <= 0)
			{
				fade = 0;
			}
			else if (fade >= 255)
			{
				fade = 255;
			}
			unsigned long colour =
				(((((0xff << 8) + (0x20 + GRand::LocalRand(32))) << 8) + (8 + GRand::LocalRand(8))) << 8) +
				GRand::LocalRand(4);
			unsigned long specular = LH3D_SCALE_COLOR(colour, fade);
			unsigned long blend = LH3D_BLEND_COLOR(0xffffff, 0xff804000, fade);
			Creature->DynamicShadow->SetColorSpecular(blend, specular);
			Creature->DrawNow();
			float glow = 0.0f;
			if (time >= 16350 && time < 17350)
			{
				glow = (float)(time - 16350);
			}
			if (time >= 17350 && time < 19350)
			{
				glow = (float)(1000 - (time - 17350) / 2);
			}
			if (time >= 31650 && time < 32650)
			{
				glow = (float)(time - 31650);
			}
			if (glow != 0.0f)
			{
				glow *= 0.001;
				if (glow <= 0.0f)
				{
					glow = 0.0f;
				}
				else if (glow >= 1.0f)
				{
					glow = 1.0f;
				}
				Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_0, 1.0f, glow * 2.0f + 1.0f, 1.0f);
			}
			glow = 0.0f;
			if (time >= 17200 && time < 18200)
			{
				glow = (float)(time - 17200);
			}
			if (time >= 18200 && time < 20200)
			{
				glow = (float)(1000 - (time - 18200) / 2);
			}
			if (time >= 36500 && time < 37500)
			{
				glow = (float)(time - 36500);
			}
			if (glow != 0.0f)
			{
				glow *= 0.001;
				if (glow <= 0.0f)
				{
					glow = 0.0f;
				}
				else if (glow >= 1.0f)
				{
					glow = 1.0f;
				}
				Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_2, 1.0f, glow * 2.0f + 1.0f, 1.0f);
			}
		}
		if (SmokeActive)
		{
			float deltaTime = LH3DTech::g_delta_time * 0.0013f;
			bool  anyAlive = false;
			for (int i = 0; i < SMOKE_PARTICLE_COUNT; i++)
			{
				SmokeParticle* particle = &Smoke->Particles[i];
				int            alpha = (int)(255.0f - particle->Age * 32.0f);
				particle->Age += deltaTime;
				if (alpha > 0)
				{
					if (alpha >= 255)
					{
						alpha = 255;
					}
					LH3DSprite* sprite = &SmokeSprites[i];
					sprite->colour = LH3DColor(particle->Colour + (alpha << 24));
					anyAlive = true;
					sprite->SetSize((particle->Size - particle->Shrink * particle->Age * 0.5f + 1.0f) * 0.75f);
					sprite->SetRotation(particle->Spin * particle->Age + (float)i);
					sprite->SetFrameNumber((int)(particle->Age * 8.0f) & 0xf);
					LHCoord coord((long)(LHSys::GetScreen().Width() * particle->ScreenX),
					              (long)(LHSys::GetScreen().Height() * particle->ScreenY));
					LH3DTech::Get3DPointFromScreen(coord, sprite->pos, particle->Depth);
					particle->ScreenY += (particle->Spin + 1.0f) * (1.0f - particle->ScreenY) * deltaTime * 0.1f;
					sprite->SetMaterial(g_smoke_mat);
					sprite->AddDrawing();
				}
			}
			SmokeActive = anyAlive;
		}
	}
	if (GGame::g_game->VideoPlayer && GGame::g_game->VideoPlayer->Bink)
	{
		BinkService(GGame::g_game->VideoPlayer->Bink);
	}
	LeaveVideoSection();
}

void FallingSpell::Update()
{
	EnterVideoSection();
	if (Active)
	{
		if (!GGame::g_game->VideoPlayer)
		{
			Stage = (FALLING_SPELL_STAGE)(Stage + 1);
		}
		if (Active && GGame::g_game->VideoPlayer)
		{
			int time = GetVideoTime();
			int delta = time - VideoTime;
			if (delta > 0)
			{
				Creature->UpdateTime(delta);
			}
			VideoTime = time;
			LHPoint  position;
			LHPoint  focus;
			LHMatrix matrix;
			Camera->GetCamera(NULL, time, &position, &focus, &matrix);
			LH3DTech::ChangeFov(QUARTER_PI_F);
			position *= FALLING_SPELL_CAMERA_SCALE;
			focus *= FALLING_SPELL_CAMERA_SCALE;
			LH3DTech::UpdateCamera(position, focus, matrix);
			if (SoundStage == FALLING_SPELL_SOUND_STAGE_NONE && time > FALLING_SPELL_RUMBLE_START_TIME)
			{
				SoundStage = FALLING_SPELL_SOUND_STAGE_RUMBLE;
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SCRIPT_SFX];
				options.SampleNumber = LH_SCRIPT_SAMPLE_SCREENRUMBLE;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			if (SoundStage == FALLING_SPELL_SOUND_STAGE_RUMBLE && time > FALLING_SPELL_FALL_START_TIME)
			{
				SoundStage = FALLING_SPELL_SOUND_STAGE_FALL;
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SPELL];
				options.SampleNumber = FALLING_SPELL_SAMPLE_FALL;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
				GGlobal::Global.audio->AudioSystem->LHSampleStop(
					GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 1, LH_SAMPLE_G_VOLCANO_02);
			}
			if (SoundStage == FALLING_SPELL_SOUND_STAGE_FALL && time > FALLING_SPELL_CREED_START_TIME)
			{
				SoundStage = FALLING_SPELL_SOUND_STAGE_CREED;
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = LH_SAMPLE_G_CREED_01;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			if (Stage == FALLING_SPELL_STAGE_INTRO && time > FALLING_SPELL_SMOKE_START_TIME)
			{
				SmokeActive = true;
				Stage = FALLING_SPELL_STAGE_SMOKE;
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = LH_SAMPLE_G_CITADELEXPLODE_01;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = LH_SAMPLE_G_VOLCANO_02;
				options.AttachedObject = (Base*)1;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			if (Stage == FALLING_SPELL_STAGE_SMOKE && time > FALLING_SPELL_SECOND_BLAST_TIME)
			{
				Stage = FALLING_SPELL_STAGE_BLAST;
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SPELL];
				options.SampleNumber = FALLING_SPELL_SAMPLE_BLAST;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = LH_SAMPLE_G_CREED_01;
				options.AttachedObject = (Base*)2;
				options.Pitch = FALLING_SPELL_CREED_PITCH;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			if (Stage == FALLING_SPELL_STAGE_BLAST && time > FALLING_SPELL_WHITEOUT_TIME)
			{
				Temple::FadeColour = 0xffffff;
				Temple::FadeTarget = 1.0f;
				Temple::FadeLevel = 0.0f;
				Temple::FadeCount = 0;
				GGlobal::Global.audio->AudioSystem->LHSampleStop(
					GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 0, LH_SAMPLE_G_CREED_01);
				GGlobal::Global.audio->AudioSystem->LHSampleStop(
					GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 2, LH_SAMPLE_G_CREED_01);
				Stage = (FALLING_SPELL_STAGE)(Stage + 1);
				GGlobal::Global.audio->AudioSystem->LHMusicStop(true);
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = LH_SAMPLE_G_CITADELEXPLODE_01;
				options.AttachedObject = (Base*)0;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			if (Stage == FALLING_SPELL_STAGE_WHITEOUT && Temple::FadeCount != 0)
			{
				Stage = FALLING_SPELL_STAGE_FADE_IN;
				Temple::FadeColour = 0xffffff;
				Temple::FadeTarget = 0.0f;
				Temple::FadeLevel = 1.0f;
				Temple::FadeCount = 0;
			}
		}
	}
	LeaveVideoSection();
}

FallingSpell::FallingSpell()
{
	Active = false;
	Creature = NULL;
}

FallingSpell::~FallingSpell()
{
	if (Active)
	{
		Close();
	}
}
