#include "FireEffect.h"

#include <math.h> /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For LH3D_SCALE_COLOR */
#include <Lionhead/LH3DLib/development/LH3DTech.h>  /* For LH3DTech::g_game_time_inc */

#include "Audio.h"
#include "Camera.h"
#include "EffectValues.h"
#include "FireGraphic.h"
#include "Game3DObject.h"
#include "Game.h"
#include "GJVnoise.h"
#include "GameOSFile.h"
#include "Global.h"
#include "MapCoords.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "Reaction.h"
#include "Utils.h"
#include "Villager.h"

const float TemperatureScale = 100.0f;
const float ConvertToTemperatureScale = 1.0f;
const float HeatTransferRate = 0.1f;
const float FireRadiusScale = 1.25f;
const float FireDamageScale = 0.1f;
const float MinCombustionTemperature = 40.0f;
const float ReactionTemperature = 100.0f;
const float SpecularTemperatureScale = 0.001f;
const float SpecularNoiseSpeed = 0.6f;
const float SpecularNoiseScale = 0.2f;

enum
{
	FIRE_EFFECT_FLAG_DELETED = 0x10,
	FIRE_EFFECT_FLAG_SOUND_PLAYING = 0x20,
};

static EffectValues BurnEffectValues(EFFECT_TYPE_BURN, 100.0f, NULL, 1.0f, NULL);

struct BurnSound
{
	FireEffect* Fire;
	float       Distance;
};

struct BurnSoundList
{
	float      MaxDistance;
	BurnSound* Sounds;
	int        Count;

	BurnSoundList()
	{
		Sounds = NULL;
		Count = 2;
		Sounds = NEW(428) BurnSound[2];
		for (int i = 0; i < Count; i++)
		{
			Sounds[i].Fire = NULL;
			Sounds[i].Distance = 0.0f;
		}
		CalculateMaxDistance();
	}
	~BurnSoundList() { delete Sounds; }

	void CalculateMaxDistance()
	{
		MaxDistance = 0.0f;
		BurnSound* sound = Sounds;
		for (int i = 0; i < Count; i++)
		{
			if (!(sound->Distance < MaxDistance))
				MaxDistance = sound->Distance;
			sound++;
		}
	}
};

static BurnSoundList BurnSounds;
static uint8_t       ProcessFlag;
static uint8_t       NewFireFlag;

FireEffect::FireEffect()
{
	SetToZero();
}

uint32_t FireEffect::GetSaveType()
{
	return GAME_THING_TYPE_FIRE_EFFECT;
}

GPlayer* FireEffect::GetPlayer()
{
	return player;
}

char* FireEffect::GetDebugText()
{
	return "SpreadEffect:";
}

FireEffect::FireEffect(Object* object, GPlayer* player, GameThing* source)
{
	SetToZero();
	field_0x30 = NewFireFlag;
	NewFireFlag = 0;
	this->source = object;
	this->thing = source;
	this->player = player;
	temperature2 = temperature = this->source->GetTemperature();
	this->source->fire_effect = this;
	GGame::g_game->GameLists.FireEffects.AddToFirst(this);
	CreateSprites();
	SetFirstCaused(this);
	SetNextCaused(NULL);
}

void FireEffect::SetToZero()
{
	field_0x34 = 0.0f;
	reaction = NULL;
	source = NULL;
	thing = NULL;
	player = NULL;
	graphic = NULL;
	field_0x38 &= 0xd0;
	field_0x30 = 0;
}

FireEffect::~FireEffect() {}

float FireEffect::GetObjectTemperature()
{
	return temperature;
}

float FireEffect::ConvertTemperatureToDamage(Object* object, float temperature)
{
	if (object == NULL)
		return 0.0f;
	float combustion = object->GetCombustionTemperature();
	if (temperature < combustion)
		return 0.0f;
	return (temperature - combustion) / combustion * object->info->DefenceMultiplier[EFFECT_TYPE_BURN] *
	       FireDamageScale;
}

void FireEffect::SetTemperature(Object* object, float temperature, GameThing* source)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL)
	{
		if (object->GetTemperature() < temperature)
			fire = Create(object, object->GetPlayer(), source);
		if (fire == NULL)
			return;
	}
	fire->temperature = temperature;
}

void FireEffect::SetOnFire(Object* object, float temperature)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL)
		fire = Create(object, object->GetPlayer(), NULL);
	if (fire != NULL)
		fire->temperature = fire->GetObjectTemperatureRange() * temperature + fire->GetObjectCombustionCeiling();
}

void FireEffect::RemoveAllFiremen()
{
	LHLinkedNode<Villager*>* next;
	for (LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		node->payload->StopFireFighting();
	}
}

void FireEffect::CleanUpPointersToMe()
{
	LHLinkedNode<Villager*>* next;
	for (LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		Villager* villager = node->payload;
		if (villager->fire_effect == this)
			villager->StopFireFighting();
	}
}

float FireEffect::ConvertTempDiffToHeatValue(float difference)
{
	return GetHeatTransferRate() * GetHeatTransferScale() * difference;
}

bool32_t FireEffect::IsInSameFireGroupAs(FireEffect* fire)
{
	if (fire != NULL)
	{
		if (GetFirstCaused() == fire->GetFirstCaused())
			return true;
		for (FireEffect* walker = GetFirstCaused(); walker != NULL; walker = walker->GetNextCaused())
		{
			if (walker == fire)
				return true;
		}
	}
	return false;
}

void FireEffect::GetFireCentre(MapCoords* centre)
{
	source->GetDefaultFireCentrePos(centre);
}

float FireEffect::GetFireRadius()
{
	float fraction = GetFireFraction();
	if (fraction > 0.0f)
	{
		if (fraction >= 1.0f)
			fraction = 1.0f;
	}
	else
		fraction = 0.0f;
	return source->GetDefaultFireRadius() * FireRadiusScale * fraction;
}

float FireEffect::GetMaxFireRadius()
{
	if (source != NULL)
		return source->GetDefaultFireRadius() * FireRadiusScale;
	return 0.0f;
}

float FireEffect::GetSafeFireRadius()
{
	float radius = 0.0f;
	if (source != NULL)
	{
		radius = (GetMaxFireRadius() >= GetFireRadius() ? GetFireRadius() : GetMaxFireRadius()) + 1.0f;
	}
	return radius;
}

float FireEffect::ConvertToTemperature(EffectValues& values)
{
	return values.numbers.values[EFFECT_TYPE_BURN] * ConvertToTemperatureScale;
}

float FireEffect::GetObjectExplosiveTemperature()
{
	return GetObjectCombustionCeiling() * 3.0f;
}

float FireEffect::GetObjectCombustionCeiling()
{
	if (source == NULL)
		return 0.0f;
	float combustion = source->GetCombustionTemperature();
	return combustion < MinCombustionTemperature ? MinCombustionTemperature : combustion;
}

float FireEffect::GetObjectTemperatureRange()
{
	float ceiling = GetObjectCombustionCeiling();
	return ceiling + ceiling;
}

float FireEffect::GetObjectAmbientTemperature()
{
	return source->Pos.GetTemperature();
}

float FireEffect::GetObjectHeatCapacity()
{
	if (source->GetHeatCapacity() < 1.0f)
		return 1.0f;
	return source->GetHeatCapacity();
}

float FireEffect::GetObjectVolume()
{
	Object* object = source;
	float   height = object->GetHeight();
	return object->GetRadius() * height * 4.0f;
}

float FireEffect::GetObjectFireDefence()
{
	return source->info->DefenceMultiplier[EFFECT_TYPE_BURN];
}

float FireEffect::GetHeatTransferRate()
{
	return HeatTransferRate;
}

float FireEffect::GetHeatTransferScale()
{
	return TemperatureScale;
}

float FireEffect::GetObjectRadius()
{
	if (source == NULL)
		return 0.0f;
	return source->GetRadius();
}

float FireEffect::GetTotalGroupRadius()
{
	float total = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->IsOnFire())
			total += fire->GetObjectRadius();
	}
	return total;
}

float FireEffect::GetHighestPriorityValueOfBurningObjects()
{
	float highest = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->source != NULL)
		{
			float priority = fire->source->info->BurningPriority;
			if (priority > highest)
				highest = priority;
		}
	}
	return highest;
}

bool32_t FireEffect::IsOnFire()
{
	return GetObjectCombustionCeiling() <= temperature;
}

bool32_t FireEffect::IsAboveReactionTemperature()
{
	return temperature >= ReactionTemperature || GetObjectCombustionCeiling() <= temperature;
}

bool32_t FireEffect::IsLessThanReactionTemperature()
{
	return temperature < ReactionTemperature && GetObjectCombustionCeiling() > temperature;
}

Object* FireEffect::GetObjectA()
{
	return source;
}

float FireEffect::GetObjectsTotalHeat()
{
	float difference = GetObjectTemperature() - GetObjectAmbientTemperature();
	return difference * GetObjectHeatCapacity();
}

FireEffect* FireEffect::GetNextCaused()
{
	return NextCaused;
}

FireEffect* FireEffect::GetFirstCaused()
{
	return FirstCaused;
}

void FireEffect::SetNextCaused(FireEffect* fire)
{
	NextCaused = fire;
}

void FireEffect::SetFirstCaused(FireEffect* fire)
{
	FirstCaused = fire;
}

bool32_t FireEffect::IsHeadOfGroup()
{
	return GetFirstCaused() == this;
}

void FireEffect::SetOutMagicHand()
{
	reaction = NULL;
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(source, REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
}

void FireEffect::AddHeat(float heat, float max_change)
{
	float change = heat / GetObjectHeatCapacity();
	if (fabs(change) > fabs(max_change))
		change = max_change;
	temperature += change;
}

float FireEffect::GetFireHeight()
{
	float range = GetObjectTemperatureRange() - GetObjectAmbientTemperature();
	if (range < 0.0001f)
		range = 0.0001f;
	float fraction = (temperature - GetObjectAmbientTemperature()) / range;
	if (fraction > 0.0f)
	{
		if (fraction >= 1.0f)
			fraction = 1.0f;
	}
	else
		fraction = 0.0f;
	return source->GetHeight() * FireRadiusScale * fraction;
}

float FireEffect::GetFireFraction()
{
	float range = GetObjectTemperatureRange() - GetObjectCombustionCeiling() * 0.8f;
	float fraction = (temperature - GetObjectCombustionCeiling() * 0.8f) / range;
	if (source->GetLife() * 2.0f <= fraction)
		fraction = source->GetLife() * 2.0f;
	if (fraction > 0.0f)
	{
		if (fraction < 1.0f)
			return fraction;
		return 1.0f;
	}
	return 0.0f;
}

FireEffect* FireEffect::GetNearestFireTo(const MapCoords& pos)
{
	FireEffect* fire = GetFirstCaused();
	FireEffect* nearest = NULL;
	if (fire == NULL)
		return NULL;
	float bestDistance = 10000000.0f;
	for (; fire != NULL; fire = fire->GetNextCaused())
	{
		Object* object = fire->GetObjectA();
		if (object != NULL)
		{
			MapCoords centre;
			object->GetDefaultFireCentrePos(&centre);
			float defaultRadius = object->GetDefaultFireRadius();
			float radius =
				fire->GetSafeFireRadius() < defaultRadius ? object->GetDefaultFireRadius() : fire->GetSafeFireRadius();
			float distance = GUtils::GetDistanceInMetres(&pos, &centre) - radius;
			if (distance < bestDistance && fire->IsAboveReactionTemperature())
			{
				bestDistance = distance;
				nearest = fire;
			}
		}
	}
	return nearest;
}

void FireEffect::CheckToSeeIfObjectIsNearOnFireObject(Object* object)
{
	if (object->IsEffectReceiver(&BurnEffectValues))
	{
		MapCoords centre;
		object->GetDefaultFireCentrePos(&centre);
		if (centre.InBounds())
		{
			for (Object* nearby = centre.FindType(OBJECT_TYPE_ANY, NULL); nearby != NULL;
			     nearby = centre.FindType(OBJECT_TYPE_ANY, nearby))
			{
				if (nearby != object && nearby->GetFireEffect() != NULL)
					nearby->GetFireEffect()->ApplyHeatToCloseObject(object);
			}
		}
	}
}

void FireEffect::CopyFromObjectToObject(Object* from, Object* to)
{
	if (from != NULL && to != NULL)
	{
		FireEffect* fromFire = from->GetFireEffect();
		if (fromFire != NULL)
		{
			FireEffect* toFire = to->GetFireEffect();
			if (toFire == NULL)
				toFire = Create(to, fromFire->GetPlayer(), fromFire->thing);
			if (toFire != NULL)
			{
				fromFire->AddToMyFireGroup(toFire);
				toFire->temperature = toFire->temperature2 = max(fromFire->temperature, toFire->temperature);
			}
		}
	}
}

void FireEffect::MoveFromObjectToObject(Object* from, Object* to)
{
	if (from != NULL && to != NULL)
	{
		FireEffect* fire = from->GetFireEffect();
		if (fire != NULL)
		{
			to->fire_effect = fire;
			from->fire_effect = NULL;
			if (fire->reaction != NULL)
				fire->reaction->SetInitiatingObject(to);
			fire->source = to;
		}
	}
}

void FireEffect::AddFireman(Villager* villager)
{
	GetFirstCaused()->Firemen.Add(villager);
}

void FireEffect::RemoveFireman(Villager* villager)
{
	GetFirstCaused()->Firemen.Remove(villager);
}

int FireEffect::GetNumFiremen()
{
	return GetFirstCaused()->Firemen.count;
}

void FireEffect::StartedMoving(int param_1)
{
	RemoveFromFireGroup();
	if (reaction != NULL)
	{
		reaction = NULL;
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(source, REACTION_REACT_TO_FIRE);
	}
	if (param_1 != 0)
		reaction = Reaction::CreateReaction(source, REACTION_REACT_TO_BURNING_OBJECT_IN_HAND, player, true);
}

static inline void AppendFiremen(LHLinkedList<Villager*>& destination, LHLinkedList<Villager*>& source)
{
	LHLinkedNode<Villager*>* last = destination.GetLastNode();
	if (last != NULL)
		last->next.Set(source.GetStart());
	else
		destination.head.Set(source.GetStart());
	destination.count += source.count;
	source.head.Set(NULL);
	source.count = 0;
}

void FireEffect::AddToMyFireGroup(FireEffect* fire)
{
	if (!IsInSameFireGroupAs(fire))
	{
		FireEffect* otherHead = fire->GetFirstCaused();
		FireEffect* myHead = GetFirstCaused();
		if (otherHead != NULL && (otherHead != fire || fire->GetNextCaused() != NULL))
		{
			AppendFiremen(GetFirstCaused()->Firemen, otherHead->Firemen);
			FireEffect* walker = otherHead;
			while (walker->GetNextCaused() != NULL)
			{
				walker->SetFirstCaused(myHead);
				walker = walker->GetNextCaused();
			}
			walker->SetFirstCaused(myHead);
			walker->SetNextCaused(GetNextCaused());
			SetNextCaused(otherHead);
		}
		else
		{
			AppendFiremen(GetFirstCaused()->Firemen, fire->Firemen);
			fire->SetNextCaused(GetNextCaused());
			SetNextCaused(fire);
			fire->SetFirstCaused(myHead);
		}
	}
}

void FireEffect::ChangeHeadTo(FireEffect* head)
{
	if (GetFirstCaused() == this)
	{
		AppendFiremen(head->Firemen, Firemen);
		FireEffect* oldHead = GetFirstCaused();
		for (FireEffect* fire = oldHead; fire != NULL; fire = fire->GetNextCaused())
		{
			if (fire->GetNextCaused() == head)
			{
				fire->SetNextCaused(head->GetNextCaused());
				head->SetFirstCaused(head);
				head->SetNextCaused(oldHead);
			}
			fire->SetFirstCaused(head);
		}
	}
}

bool32_t FireEffect::RemoveFromFireGroup()
{
	FireEffect* head = GetFirstCaused();
	if (head == this)
	{
		if (GetNextCaused() == NULL)
		{
			RemoveAllFiremen();
			return true;
		}
		CleanUpPointersToMe();
		ChangeHeadTo(GetNextCaused());
		GetFirstCaused()->SetNextCaused(GetNextCaused());
		SetFirstCaused(this);
		SetNextCaused(NULL);
		return false;
	}
	if (head != NULL)
	{
		CleanUpPointersToMe();
		if (head->GetNextCaused() != NULL)
		{
			FireEffect* fire = head;
			do
			{
				if (fire->GetNextCaused() == this)
				{
					fire->SetNextCaused(GetNextCaused());
					SetFirstCaused(this);
					SetNextCaused(NULL);
					if (fire->GetNextCaused() == NULL)
						break;
				}
				fire = fire->GetNextCaused();
			} while (fire->GetNextCaused() != NULL);
		}
	}
	return false;
}

FireEffect* FireEffect::Create(Object* object, GPlayer* player, GameThing* source)
{
	if (object->IsEffectReceiver(&BurnEffectValues) && (object->GameThing::Flags & GAME_THING_FLAG_FIREPROOF) == 0 &&
	    object->GetCombustionTemperature() != 0.0f)
	{
		FireEffect* fire = NULL;
		if ((object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
		{
			fire = NEW(440) FireEffect(object, player, source);
			if (fire != NULL)
				object->StartOnFire();
		}
		return fire;
	}
	return NULL;
}

bool32_t FireEffect::Get3DSoundPos(LHPoint* pos)
{
	if (source != NULL)
	{
		*pos = source->Pos.GetLHPoint();
		return true;
	}
	return false;
}

void FireEffect::ApplyEffectToFireEffectIfNecessary(Object* object, EffectValues& values)
{
	FireEffect* fire;
	Object*     effected = (Object*)object->GetActualObjectToEffect(values.GetCausedPlayer(), true);
	if (effected != NULL)
	{
		float temperature = ConvertToTemperature(values);
		if (temperature != 0.0f)
		{
			fire = effected->GetFireEffect();
			if (fire == NULL)
			{
				if (temperature <= 0.0f)
					return;
				fire = Create(effected, values.GetPlayer(), values.AppliedBy);
				if (fire == NULL)
					return;
			}
			float difference = fire->GetObjectAmbientTemperature() + temperature - fire->GetObjectTemperature();
			fire->AddHeat(ConvertTempDiffToHeatValue(difference), difference);
			if (effected->IsVillager(NULL) && ((Villager*)effected)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
				((Villager*)effected)->SetupOnFire(NULL);
		}
	}
}

void FireEffect::ApplyHeatToCloseObject(Object* object)
{
	if (source->IsObjectInMap() && object->IsFireMan())
		return;
	if (thing != NULL && thing == object)
		return;
	float radius = GetFireRadius();
	if (radius == 0.0f)
		return;
	if (!IsOnFire() && object->GetCombustionTemperature() > temperature)
		return;
	MapCoords objectCentre;
	MapCoords fireCentre;
	object->GetDefaultFireCentrePos(&objectCentre);
	source->GetDefaultFireCentrePos(&fireCentre);
	float distance = GUtils::GetDistanceInMetres(fireCentre, objectCentre);
	if (object->GetDefaultFireRadius() + radius <= distance)
		return;
	if (fireCentre.altitude < 3.0f || objectCentre.altitude < 3.0f)
	{
		float separation = fireCentre.altitude - objectCentre.altitude;
		if (GetFireHeight() + object->GetHeight() <= separation)
			return;
	}
	Object* effected = (Object*)object->GetActualObjectToEffect(GetPlayer(), true);
	if (effected == NULL)
		return;
	float difference = temperature - effected->GetTemperature();
	if (difference <= 0.0f)
		return;
	FireEffect* fire = effected->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(effected, GetPlayer(), NULL);
		if (fire == NULL)
			return;
	}
	float heat = ConvertTempDiffToHeatValue(difference);
	float limit = GetObjectsTotalHeat() * 0.5f;
	if (heat >= limit)
		heat = limit;
	fire->AddHeat(heat, difference);
	if (!IsOnFire())
		AddHeat(-heat, -difference);
	if ((effected->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) == 0 &&
	    fire->GetFirstCaused() != GetFirstCaused())
		AddToMyFireGroup(fire);
	if (effected->IsVillager(NULL) && ((Villager*)effected)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
		((Villager*)effected)->SetupOnFire(this);
}

static FireGraphic* CreateFireGraphic(FireEffect* fire)
{
	if (fire != NULL && fire->source != NULL && fire->source->Game3dObject != NULL)
		return NEW(1717) FireGraphic(fire);
	return NULL;
}

FireGraphic* FireEffect::CreateSprites()
{
	if (graphic != NULL)
	{
		delete graphic;
		graphic = NULL;
	}
	graphic = CreateFireGraphic(this);
	return graphic;
}

void FireEffect::ResolveLoad()
{
	CreateSprites();
}

void FireEffect::Draw()
{
	if (graphic != NULL)
	{
		graphic->Update(this, (int)LH3DTech::g_game_time_inc * 0.001f);
		graphic->Draw();
	}
}

bool32_t FireEffect::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(field_0x34);
		file.WriteIt(ProcessFlag);
		file.WriteIt(field_0x30);
		file.WriteIt(NewFireFlag);
		file.WriteIt(temperature);
		file.WriteIt(temperature2);
		file.WritePtr(source);
		file.WritePtr(thing);
		file.WritePtr(player);
		file.WritePtr(reaction);
		file.WriteIt(field_0x38);
		file.WritePtr(NextCaused);
		file.WritePtr(FirstCaused);
		file.WriteSafe(Firemen);
		file.WriteIt(ProcessFlag);
		file.WriteIt(NewFireFlag);
		return true;
	}
	return false;
}

bool32_t FireEffect::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(field_0x34);
		file.ReadIt(ProcessFlag);
		file.ReadIt(field_0x30);
		file.ReadIt(NewFireFlag);
		file.ReadIt(temperature);
		file.ReadIt(temperature2);
		file.ReadPtr((GameThing**)&source);
		file.ReadPtr((GameThing**)&thing);
		file.ReadPtr((GameThing**)&player);
		file.ReadPtr((GameThing**)&reaction);
		file.ReadIt(field_0x38);
		file.ReadPtr((GameThing**)&NextCaused);
		file.ReadPtr((GameThing**)&FirstCaused);
		file.ReadSafe(Firemen);
		file.ReadIt(ProcessFlag);
		file.ReadIt(NewFireFlag);
		return true;
	}
	return false;
}

uint32_t FireEffect::GetFireEffectSpecularColor()
{
	float intensity = SpecularTemperatureScale * temperature;
	float time =
		(GGame::g_game->data.GameTurn + GGame::g_game->TurnFraction) * SpecularNoiseSpeed + ((uint32_t)this & 0xffff);
	float level = (Noise::VLNoise1To1(time) * SpecularNoiseScale + 1.0f) * intensity;
	if (level > 0.0f)
	{
		if (level >= 1.0f)
			level = 1.0f;
	}
	else
		level = 0.0f;
	int scale = (int)((1.0f - field_0x34) * level * 255.0f);
	return LH3D_SCALE_COLOR(0xffb43c00, scale & 0xff);
}

uint32_t FireEffect::GetFireEffectCharingColor()
{
	uint32_t amount = (int)(field_0x34 * 255.0f);
	return LH3D_BLEND_COLOR(0xffffffff, 0xff505050, amount & 0xff);
}

void FireEffect::ToBeDeleted(int param_1)
{
	GameThing::ToBeDeleted(0);
	GGame::g_game->GameLists.FireEffects.Remove(this);
	RemoveFromFireGroup();
	field_0x38 |= FIRE_EFFECT_FLAG_DELETED;
	if (source != NULL)
	{
		source->EndOnFire();
		if (reaction != NULL)
		{
			reaction = NULL;
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(source, REACTION_REACT_TO_FIRE);
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(source, REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
		}
		source->fire_effect = NULL;
		source = NULL;
	}
	if (graphic != NULL)
	{
		delete graphic;
		graphic = NULL;
	}
	for (int i = 0; i < BurnSounds.Count; i++)
	{
		BurnSound* sound = &BurnSounds.Sounds[i];
		if (sound->Fire == this)
		{
			StopBurnSound();
			sound->Fire = NULL;
			sound->Distance = 0.0f;
			BurnSounds.CalculateMaxDistance();
			return;
		}
	}
}

void FireEffect::StopBurnSound()
{
	if ((field_0x38 & FIRE_EFFECT_FLAG_SOUND_PLAYING) != 0)
	{
		GGlobal::Global.audio->StopPlayingSoundEffect(this, 2, AUDIO_SFX_BANK_TYPE_IN_GAME);
		field_0x38 &= ~FIRE_EFFECT_FLAG_SOUND_PLAYING;
	}
}

void FireEffect::PlayBurnSound()
{
	LHPoint pos;
	if (Get3DSoundPos(&pos) == 1)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		field_0x38 |= FIRE_EFFECT_FLAG_SOUND_PLAYING;
		options.AttachedObject = this;
		options.SampleNumber = 2;
		options.Positional = true;
		options.Follow = true;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

void FireEffect::ProcessList()
{
	ProcessFlag = 0;
	for (int i = 0; i < BurnSounds.Count; i++)
	{
		BurnSound* sound = &BurnSounds.Sounds[i];
		if (sound->Fire != NULL)
			sound->Distance =
				GUtils::GetDistanceInMetres(sound->Fire->GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
	}
	BurnSounds.CalculateMaxDistance();
	FireEffect* next;
	for (FireEffect* fire = GGame::g_game->GameLists.FireEffects.head; fire != NULL; fire = next)
	{
		next = fire->next;
		if ((fire->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0 && fire->field_0x30 == ProcessFlag)
			fire->Process();
	}
	for (int j = 0; j < BurnSounds.Count; j++)
	{
		BurnSound* sound = &BurnSounds.Sounds[j];
		if (sound->Fire != NULL)
			sound->Fire->PlayBurnSound();
	}
}

void FireEffect::DebugDraw() {}

bool Object::GetPSysFireFlameMatrix(LHMatrix* matrix)
{
	if (Game3dObject == NULL)
		return false;
	*matrix = Game3dObject->matrix;
	return true;
}

uint32_t Object::GetPSysFireMaxFlames()
{
	if (Game3dObject == NULL)
		return 0;
	float radius = Get2DRadius();
	float height = GetHeight();
	float size = radius > height ? radius : height;
	if (IsAnyKindOfTree())
		return 2;
	return size < 3.0f ? 2 : 7;
}
