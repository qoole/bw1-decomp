#include <windows.h> /* For min */

#include "GameTimeConstants.h"
#include "WhiteColour.h"
#include "PlayerComputer.h"

#include <Lionhead/LH3DLib/development/LH3DLine.h>

#include "Creature.h"
#include "Game.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "Player.h"
#include "Spell.h"
#include "SpellIcon.h"
#include "Utils.h"
#include "WorshipSpellIcon.h"

static float unused = 0.0f;

bool32_t GComputerPlayer::CastSpellOnObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	ValidateObject(icon != NULL, "No icon");
	ValidateObject(object != NULL, "No object to cast on");
	if (icon && object)
	{
		AddLookAndLearn(&node, object, object->life, 1, 500);
		MAGIC_TYPE type = icon->GetMagicType();
		float      angle = object->GetYAngle();
		float      distance = object->GetRadius() * 1.5;
		MapCoords  pos = object->Pos + GUtils::GetPosFromAngle(angle, distance);
		CastSpellFromGestureOrIcon(icon);
		CastSpell(object, icon, 0.0f);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
		                          PlayerSubActionArgument::CreateList(NEW(32) PlayerSubActionArgument(8.0f)));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CLOSE_DOWN_CURRENT_SPELL, PlayerSubActionArgument::NullList());
		return true;
	}
	return false;
}

GComputerSpellCast::GComputerSpellCast(Spell* spell)
{
	TheSpell = spell;
	CastTurn = GGame::g_game->data.GameTurn;
}

bool32_t GComputerSpellCast::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(TheSpell);
		file.WriteIt(CastTurn);
		return true;
	}
	return false;
}

bool32_t GComputerSpellCast::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&TheSpell);
		file.ReadIt(CastTurn);
		return true;
	}
	return false;
}

void GComputerPlayer::ValidateSpells()
{
	LHLinkedNode<GComputerSpellCast*>* node = SpellCasts.GetStart();
	while (node != NULL)
	{
		GComputerSpellCast*                cast = node->payload;
		LHLinkedNode<GComputerSpellCast*>* next = node->next.Get();
		if ((cast->TheSpell->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == GAME_THING_FLAG_UNAVAILABLE)
		{
			SpellCasts.Remove(cast);
			delete cast;
		}
		node = next;
	}
}

void GComputerPlayer::AddSpellCast(Spell* spell)
{
	SpellCasts.Add(NEW(92) GComputerSpellCast(spell));
}

bool GComputerPlayer::IsSpellAtPos(const MapCoords& pos, MAGIC_TYPE type, float radius)
{
	for (LHLinkedNode<GComputerSpellCast*>* node = SpellCasts.GetStart(); node != NULL; node = node->next.Get())
	{
		Spell* spell = node->payload->TheSpell;
		if (abs(spell->SpellCastPos.x - pos.x) < 0x2000 && abs(spell->SpellCastPos.z - pos.z) < 0x2000 &&
		    spell->magic_type == type && (spell->GetRadius() >= radius || radius == 0.0f))
		{
			return true;
		}
	}
	return false;
}

bool GComputerPlayer::CastSpellFromGestureOrIcon(WorshipSpellIcon* icon)
{
	MAGIC_TYPE type = icon->GetMagicType();
	if (GUtils::GetDistanceInMetres(GetHandPos(), icon->Pos) < 200.0f)
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(119) PlayerSubActionArgument(icon)));
	}
	else
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_GESTURE,
		                          PlayerSubActionArgument::CreateList(NEW(124) PlayerSubActionArgument(type),
		                                                              NEW(125) PlayerSubActionArgument(0)));
	}
	ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_WORSHIPPERS_CHANT_FOR_SPELL,
	                          PlayerSubActionArgument::CreateList(NEW(129) PlayerSubActionArgument(type),
	                                                              NEW(130) PlayerSubActionArgument(icon)));
	return true;
}

void DrawSpellCasts(LHLinkedList<GComputerSpellCast*>* casts)
{
	for (LHLinkedNode<GComputerSpellCast*>* node = casts->GetStart(); node != NULL; node = node->next.Get())
	{
		MapCoords pos = node->payload->TheSpell->SpellCastPos;
		LHPoint   from;
		LHPoint   to;
		from = pos.GetLHPoint();
		to = from;
		to.y += 20.0f;
		LH3DColor color(128, 255, 128);
		LH3DLine::AddLine(from, to, &color, NULL);
	}
}

bool GComputerPlayer::CastSpell(Object* object, WorshipSpellIcon* icon, float radius)
{
	MapCoords  edge = object->GetNearestEdgeToPos(GetHandPos());
	MAGIC_TYPE type = icon->GetMagicType();
	switch (type)
	{
	case MAGIC_TYPE_FIREBALL:
	case MAGIC_TYPE_FIREBALL_PU_ONE:
	case MAGIC_TYPE_FIREBALL_PU_TWO:
	case MAGIC_TYPE_LIGHTNING_BOLT:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO: {
		MapCoords hand_edge = object->GetNearestEdgeToPos(GetHandPos());
		MapCoords inside;
		inside.x = 0;
		inside.z = 0;
		inside.altitude = 0.0f;
		if (GetPlayer()->FindNearestPosInsideInfluence(hand_edge, inside))
		{
			hand_edge.GetDistance(inside);
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
				PlayerSubActionArgument::CreateList(NEW(171) PlayerSubActionArgument(inside.GetLHPoint())));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_STOP_WHEN_OUT_OF_INFLUENCE,
				PlayerSubActionArgument::CreateList(NEW(174) PlayerSubActionArgument(hand_edge.GetLHPoint())));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_CAST_SPELL_TOWARD_POS,
				PlayerSubActionArgument::CreateList(NEW(177) PlayerSubActionArgument(hand_edge.GetLHPoint()),
			                                        NEW(178) PlayerSubActionArgument(type),
			                                        NEW(179) PlayerSubActionArgument(icon)));
		}
		return true;
	}
	case MAGIC_TYPE_EXPLOSION_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_TWO:
	case MAGIC_TYPE_HEAL:
	case MAGIC_TYPE_HEAL_PU_ONE:
	case MAGIC_TYPE_TELEPORT:
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_FOOD:
	case MAGIC_TYPE_FOOD_PU_ONE:
	case MAGIC_TYPE_WOOD:
	case MAGIC_TYPE_WATER:
	case MAGIC_TYPE_WATER_PU_ONE:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(199) PlayerSubActionArgument(object),
		                                                              NEW(200) PlayerSubActionArgument(type),
		                                                              NEW(200) PlayerSubActionArgument(icon)));
		return true;
	case MAGIC_TYPE_STORM_WIND_RAIN:
	case MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING:
	case MAGIC_TYPE_TORNADO:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(209) PlayerSubActionArgument(object->Pos.GetLHPoint())));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
		                          PlayerSubActionArgument::CreateList(
									  NEW(212) PlayerSubActionArgument(object->Pos.GetLHPoint()),
									  NEW(213) PlayerSubActionArgument(type), NEW(214) PlayerSubActionArgument(radius),
									  NEW(215) PlayerSubActionArgument(icon)));
		return true;
	case MAGIC_TYPE_CREATURE_SPELL_FREEZE:
	case MAGIC_TYPE_CREATURE_SPELL_SMALL:
	case MAGIC_TYPE_CREATURE_SPELL_BIG:
	case MAGIC_TYPE_CREATURE_SPELL_WEAK:
	case MAGIC_TYPE_CREATURE_SPELL_STRONG:
	case MAGIC_TYPE_CREATURE_SPELL_FAT:
	case MAGIC_TYPE_CREATURE_SPELL_THIN:
	case MAGIC_TYPE_CREATURE_SPELL_INVISIBLE:
	case MAGIC_TYPE_CREATURE_SPELL_COMPASSION:
	case MAGIC_TYPE_CREATURE_SPELL_ANGRY:
	case MAGIC_TYPE_CREATURE_SPELL_HUNGRY:
	case MAGIC_TYPE_CREATURE_SPELL_FRIGHTENE:
	case MAGIC_TYPE_CREATURE_SPELL_TIRED:
	case MAGIC_TYPE_CREATURE_SPELL_ILL:
	case MAGIC_TYPE_CREATURE_SPELL_THIRSTY:
	case MAGIC_TYPE_CREATURE_SPELL_ITCHY:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(239) PlayerSubActionArgument(object),
		                                                              NEW(240) PlayerSubActionArgument(type),
		                                                              NEW(240) PlayerSubActionArgument(icon)));
		return true;
	}
	return true;
}

bool GComputerPlayer::CastSpell(const MapCoords& pos, WorshipSpellIcon* icon, float radius)
{
	MAGIC_TYPE type = icon->GetMagicType();
	float      angle = pos.GetAngle(GetHandPos());
	MapCoords  target = pos + GUtils::GetPosFromAngle(angle, radius);
	switch (type)
	{
	case MAGIC_TYPE_FIREBALL:
	case MAGIC_TYPE_FIREBALL_PU_ONE:
	case MAGIC_TYPE_FIREBALL_PU_TWO:
	case MAGIC_TYPE_LIGHTNING_BOLT:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO: {
		MapCoords inside;
		inside.x = 0;
		inside.z = 0;
		inside.altitude = 0.0f;
		if (GetPlayer()->FindNearestPosInsideInfluence(target, inside))
		{
			target.GetDistance(inside);
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
				PlayerSubActionArgument::CreateList(NEW(274) PlayerSubActionArgument(inside.GetLHPoint())));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_STOP_WHEN_OUT_OF_INFLUENCE,
				PlayerSubActionArgument::CreateList(NEW(277) PlayerSubActionArgument(target.GetLHPoint())));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_CAST_SPELL_TOWARD_POS,
				PlayerSubActionArgument::CreateList(NEW(280) PlayerSubActionArgument(target.GetLHPoint()),
			                                        NEW(281) PlayerSubActionArgument(type),
			                                        NEW(282) PlayerSubActionArgument(icon)));
		}
		return true;
	}
	case MAGIC_TYPE_EXPLOSION_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_TWO:
	case MAGIC_TYPE_HEAL:
	case MAGIC_TYPE_HEAL_PU_ONE:
	case MAGIC_TYPE_TELEPORT:
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_FOOD:
	case MAGIC_TYPE_FOOD_PU_ONE:
	case MAGIC_TYPE_WOOD:
	case MAGIC_TYPE_WATER:
	case MAGIC_TYPE_WATER_PU_ONE:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_POS,
		                          PlayerSubActionArgument::CreateList(
									  NEW(301) PlayerSubActionArgument(target.GetLHPoint()),
									  NEW(302) PlayerSubActionArgument(type), NEW(303) PlayerSubActionArgument(icon)));
	case MAGIC_TYPE_STORM_WIND_RAIN:
	case MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING:
	case MAGIC_TYPE_TORNADO:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
	case MAGIC_TYPE_FLOCK_FLYING:
	case MAGIC_TYPE_FLOCK_GROUND:
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(315) PlayerSubActionArgument(pos.GetLHPoint())));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
		                          PlayerSubActionArgument::CreateList(
									  NEW(318) PlayerSubActionArgument(pos.GetLHPoint()),
									  NEW(319) PlayerSubActionArgument(type), NEW(320) PlayerSubActionArgument(radius),
									  NEW(321) PlayerSubActionArgument(icon)));
		return true;
	}
	return true;
}

float GComputerPlayer::FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type, const MapCoords& pos)
{
	WorshipSpellIcon* icon;
	float             desire = FindSpellIconAndReturnDesireToCast(type, pos, &icon);
	if (icon)
	{
		node.RelevantObject = icon;
	}
	return desire;
}

float GComputerPlayer::FindSpellIconAndReturnDesireToCast(BestSpellToCastFunction best_spell, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	WorshipSpellIcon* best_icon = NULL;
	float             best_desire = 0.0f;
	for (int type = 1; type < MAGIC_TYPE_LAST; type++)
	{
		WorshipSpellIcon* spell_icon = NULL;
		float             score = (this->*best_spell)((MAGIC_TYPE)type, pos);
		if (score != 0.0f)
		{
			float desire = FindSpellIconAndReturnDesireToCast((MAGIC_TYPE)type, pos, &spell_icon) * score;
			if (desire > best_desire)
			{
				best_desire = desire;
				best_icon = spell_icon;
			}
		}
	}
	*icon = best_icon;
	return best_desire;
}

float GComputerPlayer::FindSpellIconAndReturnDesireToCast(MAGIC_TYPE type, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	if (GetPlayer()->IsMagicTypeEnabled(type))
	{
		WorshipSpellIcon* spell_icon;
		float             available = min(GetSpellAvailableTimeDesireAndIcon(type, &spell_icon), 1.0f);
		if (spell_icon)
		{
			float time = spell_icon->GetNumGameTurnsToCreate();
			if (time >= 0.0f)
			{
				float time_desire = GUtils::GetDistanceModifier(time, 2000.0f);
				float effectiveness = 1.0f;
				if (&pos)
				{
					effectiveness = CastEffectivenessAtPos(pos, type);
				}
				*icon = spell_icon;
				return min(effectiveness * time_desire * available, 1.0f);
			}
		}
	}
	return 0.0f;
}

void GComputerPlayer::ConsiderTeachingCreatureSpell(MAGIC_TYPE type)
{
	Creature* creature = GetCreature();
	if (creature)
	{
		float learn = GetMyCreaturesDesireToLearnSpell(type);
		if (GetDesireToUseCreature() < learn)
		{
			GLeashStatus* leash = GetCreature()->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
			if (leash)
			{
				float distance = GetHandPos().GetDistance(creature->Pos);
				if (GetHeightOfCreatureIgnoringShrinkingNearCitadel(*GetCreature()) * 10.0f + 200.0f > distance)
				{
					leash->ObjectAttachedTo = NULL;
				}
			}
		}
	}
}
