#include "global.h"
#include "spawn.h"

static u32 getStage0Area(Coords32* _) { return 0; }

// 0x080190FC
static u32 getSpacecraftArea(Coords32* c) {
  if (c->x < PIXEL(1200)) return 7;
  if ((c->x > PIXEL(3120)) && (c->x < PIXEL(3360))) return 7;
  if ((c->y < PIXEL(320)) && (c->x > PIXEL(3600))) return 7;
  return 0;
}

static u32 getVolcanoArea(struct Coord* c) {
  if (c->x > PIXEL(11280)) return 7;
  if ((c->x > PIXEL(7440)) && (c->x < PIXEL(7680))) return 7;
  if ((c->y > PIXEL(864)) && ((c->x > PIXEL(8640)) && (c->x < PIXEL(8880)))) return 7;
  if (c->x < PIXEL(2880)) return 0;
  if (c->x < PIXEL(4600)) return 1;
  if (c->x < PIXEL(6000)) return 2;
  if (c->x < PIXEL(7440)) return 3;
  return 4;
}

static u32 getOceanArea(Coords32* c) {
  s32 x = c->x;
  if (x > PIXEL(11152)) return 7;
  if (x > PIXEL(6960)) return 2;
  if (x >= PIXEL(6600)) return 6;
  if (x > PIXEL(1200)) return 1;
  return 0;
}

static u32 getRepairFactoryArea(Coords32* c) {
  s32 x = c->x;
  if (x <= PIXEL(6832)) {
    if (x < PIXEL(3840)) return 0;
    if (x >= PIXEL(4080)) return 1;
  }
  return 7;
}

static u32 getOldResidentialArea(Coords32* c) {
  if (c->x > PIXEL(7312)) return 7;
  if ((c->y < PIXEL(320)) && ((c->x > PIXEL(3120)) && (c->x < PIXEL(3360)))) return 7;
  if ((c->x > PIXEL(4560)) && (c->x < PIXEL(4800))) return 7;

  if (c->x >= PIXEL(4560)) {
    if (c->y < PIXEL(800)) return 1;
    return 2;
  }
  return 0;
}

static u32 getMissileFactoryArea(Coords32* c) {
  if (c->x > PIXEL(6480)) return 7;
  if (c->x > PIXEL(2160)) return 1;
  return 0;
}

static u32 getTwilightDesertArea(Coords32* c) {
  s32 x = c->x;
  if (x <= PIXEL(8640)) {
    if (x > PIXEL(4560)) return 1;
    if (x <= PIXEL(4320)) return 0;
  }
  return 7;
}

static u32 getForestArea(Coords32* c) {
  if (c->x >= PIXEL(7080)) return 7;
  if (c->x >= PIXEL(2520)) return 1;
  return 0;
}

static u32 getIceBaseArea(Coords32* c) {
  if ((c->x >= PIXEL(8280)) && (c->y < PIXEL(480))) return 7;
  if (c->x >= PIXEL(5880)) return 2;
  if ((c->x >= PIXEL(4680)) && (c->y > PIXEL(800))) return 1;
  if (c->x >= PIXEL(3480) && (c->y <= PIXEL(800))) return 1;
  return 0;
}

static u32 getAreaX2Area(Coords32* c) {
  if ((c->x > PIXEL(3952)) && (c->y < PIXEL(480))) return 7;
  if (c->y <= PIXEL(2160)) return 1;
  return 0;
}

static u32 getEnergyFactoryArea(struct Coord* c) {
  s32 x = c->x;
  if (x > PIXEL(11152)) return 7;
  if (x > PIXEL(8760)) return 1;
  if (x > PIXEL(8280)) return 5;
  if (x > PIXEL(5880)) return 1;
  if (x > PIXEL(5400)) return 6;
  if (x > PIXEL(3960)) return 0;
  if (x > PIXEL(3480)) return 5;
  return 0;
}

static u32 getSnowyPlainsArea(Coords32* c) {
  const s32 x = c->x;
  if (x > PIXEL(13440)) return 7;
  if (x > PIXEL(8400)) return 1;
  if (x > PIXEL(8160)) return 7;
  if (x > PIXEL(600)) return 0;
  return 7;
}

static u32 getSubmergedLibArea(Coords32* c) {
  if (c->y >= PIXEL(960)) {
    if (c->x > PIXEL(3120)) return 1;
    return 7;
  }

  if (c->x > PIXEL(5640)) return 1;
  if (c->x > PIXEL(5160)) return 6;
  return 0;
}

static u32 getGiantElevatorArea(Coords32* c) {
  if (c->x > PIXEL(4800)) return 7;
  if (c->x > PIXEL(4080)) return 1;
  if (c->x > PIXEL(3360)) return 6;
  return 0;
}

static u32 getSubArcadiaArea(Coords32* c) {
  if ((c->y < PIXEL(480)) && (c->x > PIXEL(1680))) return 6;
  if (c->x > PIXEL(3480)) return 7;
  if (c->x > PIXEL(1320)) return 1;
  return 0;
}

static u32 getWeilLaboArea(Coords32* c) {
  if ((c->y >= PIXEL(800)) || (c->x > PIXEL(7080))) return 7;
  if (c->x > PIXEL(5888)) return 2;

  if (c->x <= PIXEL(5520)) {
    if (c->x >= PIXEL(3240)) return 1;
    if (c->x <= PIXEL(2640)) return 0;
  }
  return 6;
}

// 0x08019578
static u32 getBaseArea(Coords32* c) {
  s32 x = c->x;
  if (x < PIXEL(480)) {
    if (c->y < PIXEL(480)) return 0;
    return 5;
  }
  if (x > PIXEL(2640)) {
    if (c->y < PIXEL(320)) {
      if (x > PIXEL(3120)) return 0;
      return 3;
    }
    if (c->y < PIXEL(640)) return 4;
    if (c->y < PIXEL(960)) return 5;
  } else {
    if (c->y < PIXEL(1440)) {
      if (x < PIXEL(1584)) return 1;
      return 2;
    }
  }
  return 5;
}

const AreaChecker gAreaCheckers[STAGE_COUNT] = {
    [ST_NONE] = (AreaChecker)getStage0Area,
    [ST_SPACECRAFT] = (AreaChecker)getSpacecraftArea,
    [ST_VOLCANO] = (AreaChecker)getVolcanoArea,
    [ST_OCEAN] = (AreaChecker)getOceanArea,
    [ST_REPAIR_FACTORY] = (AreaChecker)getRepairFactoryArea,
    [ST_OLD_RESIDENTIAL] = (AreaChecker)getOldResidentialArea,
    [ST_MISSILE_FACTORY] = (AreaChecker)getMissileFactoryArea,
    [ST_TWILIGHT_DESERT] = (AreaChecker)getTwilightDesertArea,
    [ST_ANATRE_FOREST] = (AreaChecker)getForestArea,
    [ST_ICE_BASE] = (AreaChecker)getIceBaseArea,
    [ST_AREA_X2] = (AreaChecker)getAreaX2Area,
    [ST_E_FACILITY] = (AreaChecker)getEnergyFactoryArea,
    [ST_SNOWY_PLAINS] = (AreaChecker)getSnowyPlainsArea,
    [ST_SUNKEN_LIBRARY] = (AreaChecker)getSubmergedLibArea,
    [ST_GIANT_ELEVATOR] = (AreaChecker)getGiantElevatorArea,
    [ST_SUB_ARCADIA] = (AreaChecker)getSubArcadiaArea,
    [ST_WEILS_LABO] = (AreaChecker)getWeilLaboArea,
    [ST_BASE] = (AreaChecker)getBaseArea,
};
