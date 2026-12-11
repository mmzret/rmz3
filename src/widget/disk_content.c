#include "widget/disk_content.h"

#include "bg.h"
#include "blend.h"
#include "constants/diskno.h"
#include "cyberelf_collection.h"
#include "definition.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "graphics/elf_mugshot.h"
#include "graphics/object.h"
#include "mod.h"
#include "motion.h"
#include "palette.h"
#include "palette_animation.h"
#include "system_data.h"
#include "widget.h"
#include "widget_id.h"

typedef struct DiskContent {
  ENTITY_HDR;              // 0x00
  ENTITY_SPRITE;           // 0x28
  s32 homeX;               // 0x74, 動く絵が戻ってくる X
  MotionID contentMotion;  // 0x78, 出すディスクの中身の絵
  u16 prevTileNum;         // 0x7A
  u8 alpha;                // 0x7C, 半透明の度合い, bldalpha の EVA に入れ, EVB は 16 からこれを引いた値
  u8 palSlot;              // 0x7D, 使うパレットを 6 からいくつずらすか
  u8 prevPalID;            // 0x7E
  bool8 isSub;             // 0x7F, CreateDiskContentSub で作った 2 枚目
  u8 plttAnimID;           // 0x80
} DiskContent;
static_assert(sizeof(DiskContent) == sizeof(Widget));

// 中身の絵と同じスプライトの n 番目のアニメーション
#define CONTENT_ANIM(p, n) (((p)->contentMotion & 0xFF00) | (n))

static void DiskContent_Init(DiskContent*);
static void DiskContent_Update(DiskContent*);
static void DiskContent_Die(DiskContent*);

const WidgetRoutine gDiskContentRoutine = {
    [ENTITY_INIT] = (void*)DiskContent_Init,
    [ENTITY_UPDATE] = (void*)DiskContent_Update,
    [ENTITY_DIE] = (void*)DiskContent_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateDiskContent(GameState* g, DiskIDu8 disk, bool8 isChara, MotionID motion, s32 x, s32 y, u8 palSlot) {
  DiskContent* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_DISK_CONTENT);
    p->owner = (Entity*)g;
    p->work[0] = disk, p->work[1] = isChara;
    p->pos.x = x, p->pos.y = y;
    p->contentMotion = motion;
    p->palSlot = palSlot;
    p->isSub = 0;
  }
  return (void*)p;
}

Entity* CreateDiskContentSub(GameState* g, DiskIDu8 disk, bool8 isChara, MotionID motion, s32 x, s32 y, u8 palSlot) {
  DiskContent* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_DISK_CONTENT);
    p->owner = (Entity*)g;
    p->work[0] = disk, p->work[1] = isChara;
    p->pos.x = x, p->pos.y = y;
    p->contentMotion = motion;
    p->palSlot = palSlot;
    p->isSub = 1;
  }
  return (void*)p;
}

// 残差はエルフのディスクで gElfFlags の番地を読む ldr とディスクの番号の ldrb の順番 1 か所のみ (原典は番地が先)
// 試済: gElfFlags + 番号 - 20, &gElfFlags[番号] - 20, 番号を s32 / u32 の変数に取る, *(u32*) のシフトで読む, 2 文を 1 文にまとめる, 顔の絵のマクロをシンボルから作る (悪化)
// 原典の順は「gElfFlags の番地, 番号の ldrb, ポインタの値, 足す, 20 を引く」で, gElfFlags を足し算の左の項として先に展開した形, (gElfFlags - 20)[番号] は今と同じ, エルフ番号を CyberElfID (u8) の変数に取ると切り詰めが入って悪化
NON_MATCH static void DiskContent_Init(DiskContent* p) {
#ifdef NONMATCHING_C
  GameState* g = (GameState*)p->owner;
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);

  // 改造カードで見た目が変わる人
  if (p->work[0] == DISK_ANDREW - 1 && FLAG(gSystemSaveData.flags, MOD_YOUNG_ANDREW)) {
    p->contentMotion = MOTION(OM189_FAUCON, 0);
    p->pos.y += PIXEL(6);
  }
  if (p->work[0] == DISK_ALOUETTE - 1 && FLAG(gSystemSaveData.flags, MOD_ALOUETTE_DRESS)) {
    p->contentMotion = MOTION(OM187_ALOUETTE, 3);
    p->palSlot = 2;
  }

  // ディスクと E クリスタルは, 見た目の設定に合わせた色にする
  if (p->contentMotion == MOTION(OM176_RESULT_DISK, 10)) {
    if (gSystemSaveData.disk == 1) {
      p->contentMotion = MOTION(OM177_RESULT_DISK_BLUE, 10);
    } else if (gSystemSaveData.disk == 2) {
      p->contentMotion = MOTION(OM178_RESULT_DISK_RED, 10);
    }
  }
  if (p->contentMotion == MOTION(OM170_ECRYSTAL, 4)) {
    if (gSystemSaveData.crystal == 1) {
      p->contentMotion = MOTION(OM171_ECRYSTAL_BALL, 4);
    } else if (gSystemSaveData.crystal == 2) {
      p->contentMotion = MOTION(OM172_ECRYSTAL_GREEN, 4);
    }
  }

  if (p->work[0] >= DISK_ELF_MARTINA - 1 && p->work[0] <= 93) {
    // エルフは顔の絵を OM143_CYBERELF_ICON の場所に読み込む, モーションの上位バイトは顔の番号 + OM143_CYBERELF_ICON
    p->prevTileNum = gCharaTilenums[OM143_CYBERELF_ICON];
    p->prevPalID = gCharaPalIDs[OM143_CYBERELF_ICON];
    gObjectTilenums[OM143_CYBERELF_ICON] = 640;
    gObjectPalIDs[OM143_CYBERELF_ICON] = 6;
    p->contentMotion = (p->contentMotion >> 8) - OM143_CYBERELF_ICON;
    p->contentMotion -= ((ElfFlagsBits*)&gElfFlags[p->work[0] - (DISK_ELF_MARTINA - 1)])->growth;
    RequestGraphicTransfer(ELF_MUGSHOT_GRAPHIC(p->contentMotion), (void*)((640 - ELF_MUGSHOT_GRAPHIC(p->contentMotion)->tileId) * 32 + 0x10000));
    LoadPalette(ELF_MUGSHOT_PALETTE(p->contentMotion), (6 - ELF_MUGSHOT_PALETTE(p->contentMotion)->dst) * 32 + 512);
    p->contentMotion = MOTION(OM143_CYBERELF_ICON, 0);
  } else if (p->work[1]) {
    p->prevTileNum = gCharaTilenums[p->contentMotion >> 8];
    p->prevPalID = gCharaPalIDs[p->contentMotion >> 8];
    {
      u32 id = p->contentMotion >> 8;
      gCharaTilenums[id] = 640, gCharaPalIDs[id] = 6;
    }
  } else {
    p->prevTileNum = gObjectTilenums[p->contentMotion >> 8];
    p->prevPalID = gObjectPalIDs[p->contentMotion >> 8];
    if (p->isSub) {
      {
        u32 id = p->contentMotion >> 8;
        gObjectTilenums[id] = 768, gObjectPalIDs[id] = 7;
      }
      LOAD_OBJECT_GRAPHIC(p->contentMotion >> 8);
    } else {
      {
        u32 id = p->contentMotion >> 8;
        gObjectTilenums[id] = 640, gObjectPalIDs[id] = 6;
      }
      LOAD_OBJECT_GRAPHIC(p->contentMotion >> 8);
    }
  }

  if (p->work[0] < DISK_FILE_N) {
    EnableSpriteAnimation_Affine(p);
    if (p->work[0] < DISK_ULTIMA_FOOT) {
      p->spr.mag.y = p->spr.mag.x = 480;
    } else {
      p->spr.mag.y = p->spr.mag.x = 488;
    }
  } else {
    EnableSpriteAnimation_Normal(p);
  }
  if (p->work[1]) {
    SetSpriteTableChara(p);
  }
  SetSpriteAnimation(p, p->contentMotion);
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  ForceEntityPalette(p, p->palSlot + 6);
  SET_FACING_2(p, FALSE);
  SET_YFLIP_2(p, FALSE);
  p->alpha = 0;
  p->plttAnimID = 0;
  if (!p->isSub && p->work[0] == DISK_BLIZZACK_STAGROFF_R - 1) {
    CreateDiskContentSub(g, p->work[0], 0, MOTION(OM100_BLIZZACK_HORNS, 1), p->pos.x, p->pos.y, 0);
  }
  if (p->work[0] == DISK_PREA - 1) {
    p->plttAnimID = PANIM_20;
  }
  if (p->work[0] == DISK_CREA - 1) {
    p->plttAnimID = PANIM_15;
  }
  if (p->plttAnimID) {
    StartPaletteAnimation(p->plttAnimID, ((p->palSlot + 6) * 32) | 512);
  }
  DiskContent_Update(p);
#else
  INCFUNC("asm/func/DiskContent_Init.inc");
#endif
}

// 四天王のディスクは中身の絵を動かし, 絵を出すときは薄い色から濃くしていく
static void DiskContent_Update(DiskContent* p) {
  GameState* g = (GameState*)p->owner;

  if (DEX_STATE(g)->exiting) {
    SET_WIDGET_ROUTINE(p, ENTITY_DIE);
    DiskContent_Die(p);
    return;
  }
  if (p->plttAnimID) {
    StepPaletteAnimation(p->plttAnimID);
  }
  if (g->mode[2] == 2 && p->mode[1] < 2) {
    p->mode[1] = 3;
  }

  if (p->work[0] == DISK_HARPUIA - 1) {
    switch (p->mode[2]) {
      case 0:
        p->work[2] = 32;
        p->mode[2]++;
        FALLTHROUGH;
      case 1:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 1));
          p->mode[2]++;
        }
        break;
      case 2:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 3:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 22));
          p->mode[2]++;
        }
        break;
      case 4:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 23));
          p->mode[2]++;
        }
        break;
      case 5:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 24));
          p->mode[2]++;
        }
        break;
      case 6:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 8;
          p->mode[2]++;
        }
        break;
      case 7:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 16));
          p->mode[2]++;
        }
        break;
      case 8:
        if ((p->motion).cmdIdx > 3) {
          p->pos.y -= PIXEL(23);
          p->mode[2]++;
        }
        break;
      case 9:
        p->pos.x -= PIXEL(0.375);
        if ((p->motion).cmdIdx > 4) {
          p->pos.y -= PIXEL(12);
          p->mode[2]++;
        }
        break;
      case 10:
        p->pos.x -= PIXEL(0.375);
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 11:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 10));
          p->mode[2]++;
        }
        break;
      case 12:
        break;
    }
  }

  if (p->work[0] == DISK_FEFNIR - 1) {
    switch (p->mode[2]) {
      case 0:
        p->homeX = p->pos.x;
        UNK_COORD(p)->y = p->pos.y;
        p->work[2] = 32;
        p->mode[2]++;
        FALLTHROUGH;
      case 1:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 12));
          p->mode[2]++;
        }
        break;
      case 2:
        if ((p->motion).cmdIdx >= 3) {
          VELOCITY(p)->x = -PIXEL(4);
          p->mode[2]++;
        }
        break;
      case 3:
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x += PIXEL(0.21875);
        if (VELOCITY(p)->x > PIXEL(0.5)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 13));
          p->work[2] = 4;
          p->mode[2]++;
        }
        break;
      case 4:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 14));
          p->mode[2]++;
        }
        break;
      case 5:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 15));
          p->mode[2]++;
        }
        break;
      case 6:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 7:
        if (p->work[2]-- == 0) {
          SET_FACING_2(p, TRUE);
          SetSpriteAnimation(p, CONTENT_ANIM(p, 17));
          VELOCITY(p)->y = -PIXEL(4);
          p->mode[2]++;
        }
        break;
      case 8:
        if ((p->motion).cmdIdx > 2) {
          p->pos.y += VELOCITY(p)->y;
          VELOCITY(p)->y += PIXEL(0.25);
          p->pos.x += PIXEL(0.75);
          if (VELOCITY(p)->y > 0) {
            SetSpriteAnimation(p, CONTENT_ANIM(p, 18));
            p->mode[2]++;
          }
        }
        break;
      case 9:
        p->pos.y += VELOCITY(p)->y;
        VELOCITY(p)->y += PIXEL(0.25);
        p->pos.x += PIXEL(1);
        if (p->pos.y > UNK_COORD(p)->y) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 19));
          p->pos.y = UNK_COORD(p)->y;
          p->mode[2]++;
        }
        break;
      case 10:
        if ((p->motion).cmdIdx > 1) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 3));
          VELOCITY(p)->x = -PIXEL(0.75);
          VELOCITY(p)->y = -PIXEL(3);
          p->mode[2]++;
        }
        break;
      case 11:
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        VELOCITY(p)->y += PIXEL(0.25);
        if (p->pos.y > UNK_COORD(p)->y) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 0));
          p->pos.y = UNK_COORD(p)->y;
          p->mode[2] = 100;
        }
        break;
      case 100:
        p->work[2] = 8;
        p->mode[2]++;
        FALLTHROUGH;
      case 101:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 22));
          p->mode[2]++;
        }
        break;
      case 102:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 23));
          p->mode[2]++;
        }
        break;
      case 103:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 24));
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 104:
      case 106:
      case 108:
      case 110:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 25));
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 105:
      case 107:
      case 109:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 24));
          p->work[2] = 16;
          p->mode[2]++;
        }
        break;
      case 111:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 26));
          SET_FACING_2(p, FALSE);
          p->mode[2]++;
        }
        break;
      case 112:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 0));
          p->mode[2]++;
        }
        break;
    }
  }

  if (p->work[0] == DISK_LEVIATHAN - 1) {
    switch (p->mode[2]) {
      case 0:
        p->work[2] = 24;
        p->mode[2]++;
        FALLTHROUGH;
      case 1:
        p->pos.x -= PIXEL(0.5);
        if (p->work[2]-- == 0) {
          p->work[2] = 16;
          SetSpriteAnimation(p, CONTENT_ANIM(p, 1));
          p->mode[2]++;
        }
        break;
      case 2:
        p->pos.x -= PIXEL(0.25);
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 0));
          p->work[2] = 32;
          p->mode[2]++;
        }
        break;
      case 3:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 4));
          p->work[2] = 60;
          p->mode[2]++;
        }
        break;
      case 4:
        p->pos.y -= PIXEL(0.125);
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 5));
          p->mode[2]++;
        }
        break;
      case 5:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 9));
          p->mode[2]++;
        }
        break;
      case 6:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 10));
          p->mode[2]++;
        }
        break;
      case 7:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 11));
          p->mode[2]++;
        }
        break;
      case 8:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 12));
          p->mode[2]++;
        }
        break;
      case 9:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 8;
          p->mode[2] = 13;
        }
        break;
      case 10:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 14));
          p->work[2] = 8;
          p->mode[2]++;
        }
        break;
      case 11:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 15));
          p->mode[2]++;
        }
        break;
      case 12:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 8;
          p->mode[2]++;
        }
        break;
      case 13:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 20));
          p->mode[2]++;
        }
        break;
      case 14:
        break;
    }
  }

  if (p->work[0] == DISK_PHANTOM - 1) {
    switch (p->mode[2]) {
      case 0:
        p->homeX = p->pos.x;
        UNK_COORD(p)->y = p->pos.y;
        p->work[2] = 24;
        p->mode[2]++;
        FALLTHROUGH;
      case 1:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 1));
          p->mode[2]++;
        }
        break;
      case 2:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 2));
          p->work[2] = 0;
          p->mode[2]++;
        }
        break;
      case 3:
        p->work[2]++;
        if (p->work[2] & 1) {
          p->pos.x += p->work[2] * PIXEL(0.5);
        } else {
          p->pos.x -= p->work[2] * PIXEL(0.5);
        }
        if (p->work[2] > 120) {
          VELOCITY(p)->x = -PIXEL(4);
          UNK_COORD(p)->x = 40;
          SetSpriteAnimation(p, CONTENT_ANIM(p, 12));
          p->mode[2]++;
        }
        break;
      case 4:
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x += UNK_COORD(p)->x;
        if (VELOCITY(p)->x > -PIXEL(1)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 13));
          p->mode[2]++;
        }
        break;
      case 5:
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x += UNK_COORD(p)->x;
        if (VELOCITY(p)->x > -(UNK_COORD(p)->x * 10)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 0));
          p->work[2] = 8;
          p->mode[2]++;
        }
        break;
      case 6:
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x += UNK_COORD(p)->x;
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 3));
          p->mode[2]++;
        }
        break;
      case 7:
        if ((p->motion).cmdIdx >= 3) {
          VELOCITY(p)->y = -PIXEL(3.75);
          VELOCITY(p)->x = (p->homeX - p->pos.x) / 30;
          p->mode[2]++;
        }
        break;
      case 8:
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        VELOCITY(p)->y += PIXEL(0.25);
        if (p->pos.y > UNK_COORD(p)->y) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 4));
          p->pos.y = UNK_COORD(p)->y;
          p->work[2] = 32;
          p->mode[2]++;
        }
        break;
      case 9:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 22));
          p->mode[2]++;
        }
        break;
      case 10:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 8;
          p->flags &= ~DISPLAY;
          p->mode[2]++;
        }
        break;
      case 11:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 23));
          p->flags |= DISPLAY;
          p->pos.y -= PIXEL(28);
          p->mode[2]++;
        }
        break;
      case 12:
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 24));
          p->work[2] = 8;
          p->mode[2]++;
        }
        break;
      case 13:
        if (IsSpriteAnimEnd(p)) {
          p->work[2] = 8;
          p->flags &= ~DISPLAY;
          p->mode[2]++;
        }
        break;
      case 14:
        if (p->work[2]-- == 0) {
          SetSpriteAnimation(p, CONTENT_ANIM(p, 25));
          p->flags |= DISPLAY;
          p->pos.y += PIXEL(28);
          p->mode[2]++;
        }
        break;
      case 15:
        break;
    }
  }

  UpdateSpriteAnimation(p);

  // 絵を出すときは半透明から濃くしていき, モーダルを閉じるときは消す
  switch (p->mode[1]) {
    case 0:
      p->spr.oam.objMode = ST_OAM_OBJ_BLEND;
      p->alpha += 2;
      if (p->alpha >= 16) {
        p->alpha = 16;
        p->mode[1]++;
      }
      break;
    case 1:
      p->spr.oam.objMode = ST_OAM_OBJ_NORMAL;
      break;
    case 2:
      p->spr.oam.objMode = ST_OAM_OBJ_BLEND;
      p->alpha = 8;
      break;
    case 3:
      SET_WIDGET_ROUTINE(p, ENTITY_DIE);
      DiskContent_Die(p);
      return;
  }
  gBlendRegBuffer.bldalpha = (p->alpha & 0x1F) | ((16 - p->alpha) << 8);
}

static void DiskContent_Die(DiskContent* p) {
  if (p->work[1] != 0) {
    const MotionID m = p->contentMotion;
    gCharaTilenums[m >> 8] = p->prevTileNum;
    gCharaPalIDs[m >> 8] = p->prevPalID;
  } else {
    const MotionID m = p->contentMotion;
    gObjectTilenums[m >> 8] = p->prevTileNum;
    gObjectPalIDs[m >> 8] = p->prevPalID;
  }

  if (p->plttAnimID != 0) {
    RemovePaletteAnimation(p->plttAnimID);
  }

  p->flags &= ~DISPLAY;
  SET_WIDGET_ROUTINE(p, ENTITY_EXIT);
}
