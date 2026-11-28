#include "PlayerComputer.h"

CPDesireNodeInfo InfoTable4[] = {
	CPDesireNodeInfo(NULL, &GComputerPlayer::CheatFindAnyOldPlayer, NULL, 0x68, 1.0f, 1.0f, 1.001f, 5000, 1, 0),
	CPDesireNodeInfo(&GComputerPlayer::FindMyCreatureAndReturnHowSensibleToInteractWith,
                     &GComputerPlayer::CheatFindMyCreature, NULL, 0x50, 1.0f, 1.0f, 1.001f, 100, 3, 4, 5, 6, 0, 0, 0,
                     0),
	CPDesireNodeInfo(NULL, &GComputerPlayer::CheatFindAnyOldTown, NULL, 0x3c, 1.0f, 1.0f, 1.001f, 300, 7, 8, 9, 10),
	CPDesireNodeInfo(NULL, &GComputerPlayer::CheatFindAnyOldPlayer, NULL, 0x28, 1.0f, 1.0f, 1.001f, 200, 2, 11, 12, 13,
                     15, 14),
	CPDesireNodeInfo(NULL, &GComputerPlayer::CheatFindAnyOldPlayer, NULL, 0x14, 1.0f, 1.0f, 1.001f, 50, 15, 17, 16, 18),
	CPDesireNodeInfo(NULL, NULL, NULL, 0),
};
