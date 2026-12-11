#include "game.h"
#include "global.h"
#include "stagerun.h"
#include "system_data.h"
#include "widget.h"
#include "widget_id.h"

static void DiskIcon_Init(Widget*);
static void DiskIcon_Update(Widget*);
static void DiskIcon_Die(Widget*);

const WidgetRoutine gDiskIconRoutine = {
    [ENTITY_INIT] = (void*)DiskIcon_Init,
    [ENTITY_UPDATE] = (void*)DiskIcon_Update,
    [ENTITY_DIE] = (void*)DiskIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateDiskIcon(Coords32* pos, DiskIDu8 id, u8 r2) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_DISK_ICON);
    p->pos = *pos;
    p->work[0] = id, p->work[1] = r2;
  }
}

static void DiskIcon_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->pos.x += PIXEL(8);
  p->pos.y += PIXEL(13);
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 0;
  DiskIcon_Update(p);
}

// 取ったディスクのアイコン, ID 6..19 と 110 以上のディスクは回さず正面のコマで止め, 解析済みなら灰色にする
static void DiskIcon_Update(Widget* p) {
  if (p->mode[1] == 0) {
    if ((p->work[0] >= 6 && p->work[0] <= 19) || p->work[0] > 109) {
      if (gSystemSaveData.disk == 0) {
        GotoSpriteAnimation(p, MOTION(OM176_RESULT_DISK, 11), 5, 2);
      } else if (gSystemSaveData.disk == 1) {
        GotoSpriteAnimation(p, MOTION(OM177_RESULT_DISK_BLUE, 11), 5, 2);
      } else if (gSystemSaveData.disk == 2) {
        GotoSpriteAnimation(p, MOTION(OM178_RESULT_DISK_RED, 11), 5, 2);
      }
    } else {
      if (gSystemSaveData.disk == 0) {
        SetSpriteAnimation(p, MOTION(OM176_RESULT_DISK, 11));
      } else if (gSystemSaveData.disk == 1) {
        SetSpriteAnimation(p, MOTION(OM177_RESULT_DISK_BLUE, 11));
      } else if (gSystemSaveData.disk == 2) {
        SetSpriteAnimation(p, MOTION(OM178_RESULT_DISK_RED, 11));
      }
      p->mode[1]++;
    }
    if (IS_DISK_ANALYZED(gStageDiskManager.disk, p->work[0])) {
      p->mode[1] = 2;
    }
  }

  if (p->mode[1] == 1) {
    if (IS_DISK_ANALYZED(gStageDiskManager.disk, p->work[0])) {
      p->mode[1] = 2;
    }
  }

  if (p->mode[1] == 2) {
    if (gSystemSaveData.disk == 0) {
      SetSpriteAnimation(p, MOTION(OM127_DISABLED_DISK, 0));
    } else if (gSystemSaveData.disk == 1) {
      SetSpriteAnimation(p, MOTION(OM127_DISABLED_DISK, 1));
    } else if (gSystemSaveData.disk == 2) {
      SetSpriteAnimation(p, MOTION(OM127_DISABLED_DISK, 2));
    }
    p->mode[1]++;
  }
  UpdateSpriteAnimation(p);
}

static void DiskIcon_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }
