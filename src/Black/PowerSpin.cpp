#include <math.h>   /* For cos, fabs, sin */
#include <string.h> /* For wcscpy, wcslen */

#include "PowerSpin.h"

#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

PowerSpinRunner* PowerSpinRunner::First;

PowerSpinRunner* PowerSpinRunner::Create(wchar_t* text, const LHPoint& pos, const LH3DColor& colour, bool follow_hand)
{
	PowerSpinRunner* runner = NEW(20) PowerSpinRunner;
	runner->Init(text, pos);
	runner->Colour = colour;
	runner->FollowHand = follow_hand;
	return follow_hand ? runner : NULL;
}

void PowerSpinRunner::Init(wchar_t* text, const LHPoint& pos)
{
	StartPos = pos;
	PowerSpin::Init(text, pos, LHPoint(0.0f, -1.0f, 0.0f), 0.0f, 0.0f, 0);
	Time = 0.0f;
}

PowerSpinRunner::PowerSpinRunner()
{
	Next = First;
	First = this;
}

PowerSpinRunner::~PowerSpinRunner()
{
	if (First == this)
	{
		First = Next;
		return;
	}
	for (PowerSpinRunner* runner = First; runner != NULL && runner->Next != NULL; runner = runner->Next)
	{
		if (runner->Next == this)
		{
			runner->Next = Next;
			break;
		}
	}
}

PowerSpinRunner* PowerSpinRunner::Update(LHMatrix matrix, float time)
{
	Time += time;
	if (FollowHand)
	{
		LHPoint direction = matrix.GetVectorZ();
		LHPoint pos = matrix.GetPos() - direction * 0.5f;
		if (Time < 1.0f)
		{
			LHPoint cameraPosition = *LH3DTech::GetCameraPosition();
			LHPoint cameraTarget = *LH3DTech::GetCameraTarget();
			LHPoint cameraDirection = cameraTarget - cameraPosition;
			cameraDirection.Normalise();
			pos += (*LH3DTech::GetCameraPosition() - pos) * (1.0f - Time * Time);
			direction += (cameraDirection - direction) * (1.0f - Time * Time);
		}
		float angle = Time;
		Spacing = 1.0f - angle * 0.5f;
		if (Spacing < 0.0f)
		{
			Spacing = 0.0f;
		}
		AxisX = 0;
		AxisY = 2;
		PowerSpin::Update(pos, direction, sin(Time * 0.1f) * 0.5 + 1.3f, angle, 255, time * 20.0f);
		return this;
	}
	AxisX = 0;
	AxisY = 1;
	Spacing = 0.8f;
	int alpha = 255;
	if (Time > 3.0f)
	{
		alpha = (int)(255.0f - (Time - 3.0f) * 256.0f);
		if (alpha < 0)
		{
			alpha = 0;
		}
	}
	PowerSpin::Update(StartPos + LHPoint(0.0f, Time * Time * Time, 0.0f), LHPoint(0.0f, -1.0f, 0.0f),
	                  (sin(Time * 0.1f) * 0.5 + 1.3f) * Time, Time * Time * 1.4f, alpha, time * 20.0f);
	if (Time > 4.8f)
	{
		delete this;
		return NULL;
	}
	return this;
}

void PowerSpin::Init(wchar_t* text, const LHPoint& pos, const LHPoint& direction, float size, float angle, int alpha)
{
	wcscpy(Text, text);
	TextLength = wcslen(Text);
	AxisY = 2;
	Spacing = 0.2f;
	Colour = LH3DColor(0xffffffff);
	Head = 1;
	Count = 1;
	Timer = 0.0f;
	AxisX = 0;
	Position = pos;
	PowerSpinPos* p = &Positions[0];
	p->Angle = angle;
	p->Size = size;
	p->Pos = Position;
	p->Direction = direction;
	p->Alpha = alpha;
}

PowerSpin* PowerSpin::Update(const LHPoint& pos, const LHPoint& direction, float size, float angle, int alpha,
                             float time)
{
	Timer += time;
	while (Timer >= 1.0f)
	{
		Timer -= 1.0f;
		Position = pos;
		PowerSpinPos* p = &Positions[Head];
		p->Angle = angle;
		p->Size = size;
		p->Pos = Position;
		p->Direction = direction;
		p->Alpha = alpha;
		Head = (Head + 1) & (POWER_SPIN_POSITION_COUNT - 1);
		if (Count < POWER_SPIN_POSITION_COUNT)
		{
			Count++;
		}
	}
	return this;
}

void PowerSpin::Draw()
{
	static GatheringText* font = NULL;
	float                 angleStep = 6.2831855f / (float)TextLength;
	for (int i = 0; i < TextLength; i++)
	{
		if (Text[i] == L' ')
		{
			continue;
		}
		float letter = (float)i;
		float index = (float)(Head - 2) + Timer - letter * Spacing;
		if (index > (float)(Head - Count))
		{
			while (index < 0.0f)
			{
				index += (float)POWER_SPIN_POSITION_COUNT;
			}
			int           current = (int)index;
			float         fraction = index - (float)current;
			PowerSpinPos* next = &Positions[(current + 1) & (POWER_SPIN_POSITION_COUNT - 1)];
			PowerSpinPos* previous = &Positions[current];
			float         angle = (next->Angle - previous->Angle) * fraction + previous->Angle;
			float         size = (next->Size - previous->Size) * fraction + previous->Size;
			LHPoint       pos = previous->Pos + (next->Pos - previous->Pos) * fraction;
			LHPoint       direction = previous->Direction + (next->Direction - previous->Direction) * fraction;
			int           alpha = (int)((float)(next->Alpha - previous->Alpha) * fraction + previous->Alpha);
			angle -= letter * angleStep;
			LHPoint up(1.0f, 0.0f, 0.0f);
			direction.Normalise();
			if (fabs(direction.y) < 0.01f && fabs(direction.z) < 0.01f)
			{
				up = LHPoint(0.0f, 0.0f, 1.0f);
			}
			LHPoint side;
			side.CrossProduct(up, direction);
			side.Normalise();
			if (AxisY == 2)
			{
				up = direction ^ side;
			}
			else
			{
				up = side ^ direction;
			}
			LHPoint axisY = side * (float)cos(angle) + up * (float)sin(angle);
			LHPoint axisX = up * (float)cos(angle) - side * (float)sin(angle);
			pos -= axisY * size;
			if (font == NULL)
			{
				font = GatheringText::GetGameFont(GAME_FONT_DEFAULT);
			}
			int   screenX;
			int   screenY;
			float depth;
			if (LH3DTech::ProjectPoint(&pos, &screenX, &screenY, &depth))
			{
				LHMatrix matrix;
				matrix.GetVectorX() = axisX;
				matrix.GetVectorY() = direction;
				matrix.GetVectorZ() = axisY;
				matrix.GetPos() = pos;
				Colour.a = alpha <= 0 ? 0 : (alpha < 255 ? alpha : 255);
				font->DrawTextRawOriented(matrix, AxisX, AxisY, &Text[i], 1, 0.0f, 0.0f, 0.0f, size * 0.6f, 1.0f,
				                          &Colour, true, NULL);
			}
		}
	}
}
