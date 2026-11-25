#include "GameTimeConstants.h"
#include "JobInfo.h"

#include "GameInfo.h"
#include "Villager.h"
#include "VillagerInfo.h"

GJobInfo GJobInfo::InfoList[JOB_INFO_LAST];

uint32_t GJobInfo::GetJobActivity() const
{
	return Activity[GGameInfo::Info.GetSeason()];
}

uint32_t GJobInfo::GetWorkRate(const Villager* villager) const
{
	return WorkRate * villager->GetInfo()->JobEfficency;
}
