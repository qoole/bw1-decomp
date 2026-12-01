#include "GameTimeConstants.h"
#include "Climate.h"
#include "GameInfo.h"

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For LH3DSky */

#include <stdlib.h> /* For abs */
#include <string.h> /* For memset */

static float MonthTemp[12] = {0.1f, 0.0f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 0.7f, 0.4f, 0.3f, 0.2f};
static float HourTemp[24] = {0.5f, 0.4f, 0.3f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f,
                             1.0f, 1.1f, 1.2f, 1.3f, 1.5f, 1.2f, 1.1f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f};

TempInfo::TempInfo()
{
	memset(this, 0, sizeof(*this));
}

void TempInfo::Init(float min_temp, float max_temp)
{
	float hourTemp = HourTemp[(long)LH3DSky::OldSkoolTime2Time((float)(long)GameInfo.GetVisualTime())];
	GoalTemp = ActualTemp = (hourTemp * MonthTemp[(long)GameInfo.GetMonth() - 1]) * (max_temp - min_temp) + min_temp;
}

void TempInfo::Process(float min_temp, float max_temp)
{
	float hourTemp = HourTemp[(long)LH3DSky::OldSkoolTime2Time((float)(long)GameInfo.GetVisualTime())];
	GoalTemp = (hourTemp * MonthTemp[(long)GameInfo.GetMonth() - 1]) * (max_temp - min_temp) + min_temp;
	if (GoalTemp > ActualTemp)
	{
		ActualTemp = ActualTemp + abs((long)GoalTemp) * 0.1;
	}
	else
	{
		ActualTemp = ActualTemp - abs((long)GoalTemp) * 0.1;
	}
}
