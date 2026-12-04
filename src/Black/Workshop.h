#ifndef BW1_DECOMP_WORKSHOP_INCLUDED_H
#define BW1_DECOMP_WORKSHOP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>                             /* For enum RESOURCE_TYPE */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>      /* For LHLinkedList */

#include "Abode.h" /* For struct Abode */

// Forward Declares

class Base;
class Creature;
class GInterfaceStatus;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class Object;
class Game3DObject;
class GAbodeInfo;
class GScaffoldInfo;
class Pot;
class PotStructure;
class Scaffold;
class Town;
class ShowNeedsVisuals;
class Villager;

#define WORKSHOP_MAX_SCAFFOLDS        3
#define WORKSHOP_WOOD_DESIRE_EPSILON  0.0001f
#define WORKSHOP_SCAFFOLD_AREA_RADIUS 50.0f
#define WORKSHOP_EP_SCAFFOLD_0        6
#define WORKSHOP_EP_SCAFFOLD_1        7
#define WORKSHOP_EP_SCAFFOLD_2        8
#define WORKSHOP_EP_NEEDS             9
#define WORKSHOP_EP_STORE             10
#define WORKSHOP_EP_SCAFFOLD_RADIUS   5.0f
#define WORKSHOP_EP_STORE_RADIUS      10.0f
#define WORKSHOP_EP_SNAP_RADIUS       2.0f

enum WORKSHOP_SCAFFOLD_SLOT
{
	WORKSHOP_SCAFFOLD_SLOT_EMPTY = 0,
	WORKSHOP_SCAFFOLD_SLOT_MOVED = 1,
	WORKSHOP_SCAFFOLD_SLOT_2 = 2,
};

class Workshop : public Abode
{
public:
	uint32_t                ProductionTimeLeft;
	uint32_t                NumScaffolds;
	Game3DObject*           ScaffoldPreview;
	Pot*                    WoodPile;
	ShowNeedsVisuals*       NeedsVisuals;
	LHListNode<Workshop>    next;
	uint8_t                 ScaffoldSlots[0x4];
	LHLinkedList<Scaffold*> Scaffolds;

	// Override methods

	// BW1W120 00779320 BW1M119 0116c830
	virtual ~Workshop();
	// BW1W120 00779480 BW1M119 0116c610
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 007794f0 BW1M119 0116c490
	virtual void DeleteDependancys();
	// BW1W120 007797b0 BW1M119 0116bee0
	virtual void MakeFunctional();
	// BW1W120 00779750 BW1M119 0116bfa0
	virtual void RemovePotFromStructure(PotStructure* structure);
	// BW1W120 00779e00 BW1M119 0116b220
	virtual uint32_t AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
	                             const MapCoords* coords, int from_other_player);
	// BW1W120 00779ec0 BW1M119 0116b100
	virtual uint32_t RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned);
	// BW1W120 00779310 BW1M119 0116cc90
	virtual char* GetDebugText();
	// BW1W120 0077a630 BW1M119 0116a1c0
	virtual uint32_t GetShowNeedsPos(uint32_t need, MapCoords* pos);
	// BW1W120 0077a130 BW1M119 0116a880
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00779f40 BW1M119 0116ad10
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00779300 BW1M119 0116cc50
	virtual uint32_t GetSaveType();
	// BW1W120 0077a330 BW1M119 0116a830
	virtual void ResolveLoad();
	// BW1W120 007792e0 BW1M119 0116cbc0
	virtual bool32_t CanActAsAContainer(Creature* creature);
	// BW1W120 007792f0 BW1M119 0116cc10
	virtual bool32_t IsStoragePit(Creature* creature);
	// BW1W120 007792c0 BW1M119 0116cb80
	virtual bool32_t IsWorkshop();
	// BW1W120 007792d0 BW1M119 0116cb40
	virtual bool32_t IsWorkshop(Creature* creature);
	// BW1W120 0077a6d0 BW1M119 01169f70
	virtual BuildingSite* CreateBuildingSite();
	// BW1W120 0077a610 BW1M119 0116a230
	virtual void ScaffoldMoved(Scaffold* scaffold);
	// BW1W120 007797f0 BW1M119 0116bd90
	virtual uint32_t Process();
	// BW1W120 0051cbf0 BW1M119 010c72e0
	virtual void Draw();
	// BW1W120 0077a340 BW1M119 0116a700
	virtual uint32_t GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager);
	// BW1W120 007793e0 BW1M119 0116c700
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 007792b0 BW1M119 0116cb00
	virtual LH3DObject::ObjectType Get3DType();
	// BW1W120 0077a650 BW1M119 0116a130
	virtual bool32_t IsResourceStore(RESOURCE_TYPE type);
	// BW1W120 00779f20 BW1M119 0116b080
	virtual bool32_t DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status);
	// BW1W120 0077a680 BW1M119 0116a030
	virtual bool32_t DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status);

	// BW1W120 00779240 BW1M119 0116ca00
	Workshop();
	// BW1W120 00779350 BW1M119 0116c8e0
	Workshop(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
	         int wood);

	// Static methods

	// BW1W120 00779590 BW1M119 0116c360
	static Workshop* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                        float food, int wood);

	// Non-virtual methods

	// BW1W120 00779690 BW1M119 0116c070
	MapCoords GetResourcePosAndYAngle(RESOURCE_TYPE type, unsigned long index, float* y_angle);
	// BW1W120 00779450 BW1M119 inlined
	void SetToZero();
	// BW1W120 00779600 BW1M119 inlined
	uint32_t GetNumScaffolds();
	// BW1W120 00779720 BW1M119 null
	MapCoords GetResourcePos(RESOURCE_TYPE type, uint32_t index);
	// BW1W120 007797a0 BW1M119 null
	void UnreferencedEmptyFunction(int value);
	// BW1W120 00779d30 BW1M119 null
	void ClearScaffoldSlot(uint32_t position);
	// BW1W120 00779d50 BW1M119 null
	Scaffold* GetNearestScaffold(GameThingWithPos* thing);
	// BW1W120 00779dd0 BW1M119 null
	bool32_t HasScaffold(Scaffold* scaffold);
	// BW1W120 00779610 BW1M119 0116c2e0
	uint32_t GetNextScaffoldIndex();
	// BW1W120 00779630 BW1M119 0116c1d0
	void CreatePileWood();
	// BW1W120 00779a50 BW1M119 0116ba00
	GScaffoldInfo* GetProduceInfo();
	// BW1W120 007798a0 BW1M119 0116bc90
	void StartProduction();
	// BW1W120 00779910 BW1M119 0116ba50
	void CompleteProduction();
	// BW1W120 00779c10 BW1M119 0116b560
	void AddScaffold(Scaffold* scaffold);
	// BW1W120 00779c60 BW1M119 0116b3b0
	void RemoveScaffold(Scaffold* scaffold);
	// BW1W120 0077a420 BW1M119 0116a530
	bool32_t IsCloseToEP(uint32_t index, MapCoords& pos, float radius);
	// BW1W120 0077a530 BW1M119 0116a280
	void SnapToEP(Scaffold* scaffold);
	// BW1W120 00779af0 BW1M119 0116b890
	int GetSpaceInStore();
	// BW1W120 00779b20 BW1M119 0116b7d0
	uint32_t GetWoodNeedToProduce();
	// BW1W120 00779b60 BW1M119 0116b720
	float GetDesireToBeSupplied();
	// BW1W120 00779b90 BW1M119 0116b630
	float GetVisualWoodDesire();
	// BW1W120 0077a3a0 BW1M119 0116a5f0
	bool32_t IsPosWithinScaffoldAreas(MapCoords& pos);
	// BW1W120 0077a480 BW1M119 0116a3f0
	bool32_t CheckSnapToPoint(Scaffold* scaffold);
	// BW1W120 00779a60 BW1M119 0116b8e0
	MapCoords GetScaffoldCreatePos(unsigned long position, float& x_angle, float& y_angle, float& z_angle);
	// BW1W120 0051ca10 BW1M119 010c7410
	void DrawScaffold();
};

#endif /* BW1_DECOMP_WORKSHOP_INCLUDED_H */
