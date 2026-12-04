#ifndef BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H
#define BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For struct LHLinkedList */
#include <chlasm/Enum.h>                        /* For enum VILLAGER_DISCIPLE */

#include "Base.h" /* For struct Base */

// Forward Declares

class Abode;
class Creature;
class EffectValues;
class GInterfaceStatus;
class GPlayer;
class GameThingWithPos;
class LH_SamplePlayOptions;
struct MapCoords;
class Town;
class Villager;

enum RESOURCE_RAIN_TYPE
{
	RESOURCE_RAIN_TYPE_NONE = 0,
	RESOURCE_RAIN_TYPE_FOOD,
	RESOURCE_RAIN_TYPE_WOOD,
};

class GGuidance : public Base
{
public:
	enum GUIDANCE_SFX_TYPE
	{
		GUIDANCE_SFX_TYPE_0 = 0,
		GUIDANCE_SFX_TYPE_RAISE_TOTEM = 3,
		GUIDANCE_SFX_TYPE_MAKE_DISCIPLE = 4,
		GUIDANCE_SFX_TYPE_VILLAGER_DEATH = 7,
		GUIDANCE_SFX_TYPE_HELP_SPRITES = 8,
		GUIDANCE_SFX_TYPE_TOWN_BEING_ATTACKED = 9,
		GUIDANCE_SFX_TYPE_CREATURE_BEING_ATTACKED = 10,
		GUIDANCE_SFX_TYPE_CREATURE_ATTACKING_THEM = 11,
		GUIDANCE_SFX_TYPE_LOSING_VILLAGERS = 12,
		GUIDANCE_SFX_TYPE_ATTACKING_TOWN = 13,
		GUIDANCE_SFX_TYPE_LOW_ON_FOOD = 14,
		GUIDANCE_SFX_TYPE_LOW_ON_WOOD = 15,
		GUIDANCE_SFX_TYPE_INJURED_PEOPLE = 16,
		GUIDANCE_SFX_TYPE_LOW_ON_PEOPLE = 17,
		GUIDANCE_SFX_TYPE_VILLAGERS_UNHAPPY = 18,
		GUIDANCE_SFX_TYPE_LOSING_BELIEF = 19,
		GUIDANCE_SFX_TYPE_OTHER_VILLAGES = 20,
		GUIDANCE_SFX_TYPE_CREATURE_FIGHT = 21,
		GUIDANCE_SFX_TYPE_GENERAL_BAD = 22,
		GUIDANCE_SFX_TYPE_GENERAL_GOOD = 23,
		GUIDANCE_SFX_TYPE_KILLING_PEOPLE = 24,
		GUIDANCE_SFX_TYPE_GOOD_BEING_EVIL = 25,
		GUIDANCE_SFX_TYPE_EVIL_BEING_GOOD = 26,
		GUIDANCE_SFX_TYPE_WORSHIPPERS_DYING = 27,
		GUIDANCE_SFX_TYPE_VERY_GOOD = 28,
		GUIDANCE_SFX_TYPE_VERY_EVIL = 29,
		GUIDANCE_SFX_TYPE_DESTROY_BUILDING = 30,
		GUIDANCE_SFX_TYPE_JUST_TALK_WITH_NO_TEXT = 31,
		GUIDANCE_SFX_TYPE_ONE_OFF = 32,
		GUIDANCE_SFX_TYPE_COUNT = 33
	};

	enum ONE_OFF_GUIDANCE_TYPE
	{
		ONE_OFF_GUIDANCE_TYPE_ELIMINATED = 0,
		ONE_OFF_GUIDANCE_TYPE_SPOOKY = 1,
		ONE_OFF_GUIDANCE_TYPE_CHAT = 3,
		ONE_OFF_GUIDANCE_TYPE_PLAYER_LEFT = 6
	};

	struct LastThings
	{
		GameThingWithPos* thing; /* 0x0 */
		uint32_t          turn;

		// Constructors

		// BW1W120 0071aec0 BW1M119 01519920
		LastThings(GameThingWithPos* thing);
	};
	LH_SamplePlayOptions*     PlayOptions; /* 0x8 */
	int                       LastPlayedTurn[GUIDANCE_SFX_TYPE_COUNT];
	LHLinkedList<LastThings*> lastThings; /* 0x90 */
	uint32_t                  field_0x98;
	uint32_t                  field_0x9c;
	uint32_t                  field_0xa0;
	uint32_t                  field_0xa4;
	float                     field_0xa8;
	float                     NonInterpedHeartBeatPulseValue;
	float                     PreviousHeartBeatPulseValue;
	uint32_t                  field_0xb4;
	float                     HeartBeatFrequencyPerSecond;
	float                     RaiseTotemStartValue;
	uint32_t                  field_0xc0;
	uint32_t                  field_0xc4;
	uint32_t                  field_0xc8;
	GInterfaceStatus*         InterfaceStatus;
	bool32_t                  OneOffGuidanceSaid[0x7];

	// Override methods

	// BW1W120 0071ab30 BW1M119 0151a100
	virtual ~GGuidance();

	// Static methods

	// BW1W120 0071b020 BW1M119 01084710
	static void ProcessTownDesireSFX(GInterfaceStatus& status);
	// BW1W120 0071bf70 BW1M119 01517000
	static void BeliefSFX(GInterfaceStatus& status, MapCoords& pos, float strength, GUIDANCE_ALIGNMENT alignment);
	// BW1W120 0071b570 BW1M119 01518d40
	static void ResourceDropSFX(GInterfaceStatus& status, const MapCoords& pos, RESOURCE_RAIN_TYPE type);
	// BW1W120 0071b7c0 BW1M119 01517b10
	static void TownAttackSFX(GInterfaceStatus& status, Town& town, EffectValues& values);
	// BW1W120 0071d1c0 BW1M119 010852f0
	static void HelpSpritesCheckMoonPhase();
	// BW1W120 0071beb0 BW1M119 01517570
	static void StartRaiseTotemSFX(GInterfaceStatus& status, float percentage);
	// BW1W120 0071bed0 BW1M119 015173f0
	static void EndRaiseTotemSFX(GInterfaceStatus& status, float percentage);
	// BW1W120 0071bf10 BW1M119 01517210
	static void MakeDiscipleSFX(GInterfaceStatus& status, VILLAGER_DISCIPLE disciple);
	// BW1W120 0071c810 BW1M119 01516aa0
	static void VillagerDeathSFX(GInterfaceStatus& status);

	// Constructors

	// BW1W120 0071ab10 BW1M119 0151a190
	GGuidance();

	// Non-virtual methods

	// BW1W120 0071abf0 BW1M119 0151a060
	void Close();
	// BW1W120 0071ac70 BW1M119 01519d90
	void Init(GInterfaceStatus& status);
	// BW1W120 0071aee0 BW1M119 inlined
	uint32_t GetTimeBetweenPlays(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071adf0 BW1M119 01519ce0
	uint32_t GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071af50 BW1M119 01099d00
	uint32_t PlayNow(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071aff0 BW1M119 01519630
	uint32_t HelpSpritesPlayNow(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071cf90 BW1M119 015156e0
	void HelpSpritesOppositeAlignment(int good);
	// BW1W120 0071d010 BW1M119 01515520
	void HelpSpritesVeryGood();
	// BW1W120 0071d040 BW1M119 01515440
	void HelpSpritesVeryEvil();
	// BW1W120 0071c190 BW1M119 01072600
	void ProcessHeartBeatSFX();
	// BW1W120 0071c960 BW1M119 015167f0
	void HelpSpritesCreatureAttackingThem(Creature* creature, EffectValues& values);
	// BW1W120 0071c9f0 BW1M119 01516560
	void HelpSpritesAttackingTown(Town& town, EffectValues& values);
	// BW1W120 0071d070 BW1M119 015151b0
	void HelpSpritesDestroyBuilding(Abode& abode);
	// BW1W120 0071c990 BW1M119 015166c0
	void HelpSpritesLosingVillagers(Villager* villager);
	// BW1W120 0071ccc0 BW1M119 01515ee0
	void HelpSpritesLosingBelief(Town& town);
	// BW1W120 0071ca60 BW1M119 015163f0
	void HelpSpritesLowOnFood(Town& town, float strength);
	// BW1W120 0071cbe0 BW1M119 01516150
	void HelpSpritesLowOnPeople(Town& town);
	// BW1W120 0071cd40 BW1M119 01515df0
	void HelpSpritesCreatureFight(Creature& creature);
	// BW1W120 0071ceb0 BW1M119 010257a0
	void HelpSpritesAlignmentProcess(float change);
	// BW1W120 0071ce70 BW1M119 01515960
	void HelpSpritesKillingPeople(Villager& villager);
	// BW1W120 0071cd70 BW1M119 01515c30
	void HelpSpritesGeneralBad(MapCoords& coords);
	// BW1W120 0071cdf0 BW1M119 01515a70
	void HelpSpritesGeneralGood(MapCoords& coords);
	// BW1W120 0071cfe0 BW1M119 01515600
	void HelpSpritesWorshippersDying();
	// BW1W120 0071d100 BW1M119 01514f40
	void HelpSpritesCheckPlayerWatching(GPlayer* player);
	// BW1W120 0071d270 BW1M119 01514d30
	void HelpSpiritSay(unsigned long text, GUIDANCE_SFX_TYPE sfx);
	// BW1W120 0071d0b0 BW1M119 015150a0
	void HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE type);
	// BW1W120 0071cc40 BW1M119 01515fe0
	void HelpSpritesVillagerUnhappy(Town& town, float strength);
	// BW1W120 0071c3f0 BW1M119 01516e00
	void SetHeartBeatSFXFrequencyPerSecond(float frequency);
	// BW1W120 0071c450 BW1M119 01516cf0
	float GetNonInterpedHeartBeatPulseValue();
	// BW1W120 0071c430 BW1M119 0107f770
	float GetInterpedHeartBeatPulseValue();
};

#endif /* BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H */
