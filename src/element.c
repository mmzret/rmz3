#include "element.h"

#include "entity.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "vfx/element_effect.h"

// エレメント (属性) 攻撃のエフェクト (炎, 氷, 電撃) を扱う
//  - グラフィックの管理: エフェクトのグラフィックは, ゼロが装備しているエレメントチップの分だけを VRAM に読み込む (Element_Init, Element_Update, Element_RequestGraphic, Element_ReloadGraphic)
//    氷のエフェクトはエレメントチップの攻撃以外でも使われるので, 常に読み込んでおく
//  - エフェクトを付ける: 弱点の属性で攻撃された敵やボスに, その属性のエフェクトを付ける (Element_ApplyEffect, Element_IsEffectDone)

ElFxManager gElFxManager;  // 0x02030298

// ゲームプレイを始めるときに呼ぶ
void Element_Init(void) {
  gElFxManager.current = 0;
  Element_RequestGraphic(ELFX_NONE);
  gElFxManager.delay = 0;
  LOAD_OBJECT_GRAPHIC(OM028_ICE_EFFECT);  // 氷のエフェクトのグラフィックは常にロードされる
}

// 要求されたエフェクトのグラフィックを読み込む, delay の間は待つ (ボスの爆発などで VRAM を使っている間は他から delay を立てて止める)
void Element_Update(void) {
  u32 n;

  if (gElFxManager.delay != 0) {
    gElFxManager.delay--;
    return;
  }
  if (gElFxManager.requested != gElFxManager.current) {
    gElFxManager.current = gElFxManager.requested;
    if (gElFxManager.requested != ELFX_NONE) {
      n = 25 + gElFxManager.current;
      REQUEST_OBJECT_GRAPHIC(n);
    }
  }
}

// 次に読み込むエフェクトを決める, ゼロを作ったときと, メニューでエレメントチップを付け替えたときに呼ばれる
void Element_RequestGraphic(ElemFX elem_fx) {
  gElFxManager.requested = elem_fx;
  return;
}

// VRAM を書き換えられたあとに, 読み込んでいたエフェクトのグラフィックを読み直す
void Element_ReloadGraphic(void) {
  if (gElFxManager.current != 0) {
    u32 n = 25 + gElFxManager.current;
    LOAD_OBJECT_GRAPHIC(n);
  }
  if (gElFxManager.current != ELFX_ICE) {
    LOAD_OBJECT_GRAPHIC(OM028_ICE_EFFECT);
  }
}

// 敵の種類ごとに, どのエフェクトの属性が弱点か (1 なら弱点), 列は ElemFX の順 (なし, 電撃, 炎, 氷)
// 行は Element_ApplyEffect の idx, 0 は雑魚に共通で, 9 以降はボスごと
static const ALIGNED(4) u8 sWeakElements[34][4] = {
    {0, 1, 1, 1},
    {0, 0, 1, 1},
    {0, 1, 0, 1},
    {0, 1, 1, 0},
    {0, 1, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 1},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 1},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 1},
    {0, 0, 0, 1},
    {0, 0, 0, 0},
    {0, 0, 0, 1},
    {0, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
};

// ボスに電撃のエフェクトを付けるときに, エフェクトを散らして置く位置 (基準の位置からのずれ)
static const Coords32 sThunderSpreadOffsets[7] = {
    {PIXEL(0),   PIXEL(0)  },
    {-PIXEL(28), PIXEL(0)  },
    {PIXEL(28),  PIXEL(0)  },
    {-PIXEL(14), -PIXEL(28)},
    {PIXEL(14),  -PIXEL(28)},
    {-PIXEL(14), PIXEL(28) },
    {PIXEL(14),  PIXEL(28) },
};  // 0x0835E01C

// ボスに炎か氷のエフェクトを付けるときに, エフェクトを散らして置く位置 (基準の位置からのずれ)
static const Coords32 sFlameIceSpreadOffsets[4] = {
    {-PIXEL(14), -PIXEL(14)},
    {PIXEL(14),  -PIXEL(14)},
    {-PIXEL(14), PIXEL(14) },
    {PIXEL(14),  PIXEL(14) }
};  // 0x0835E054

ElementEffect* CreateThunderEffect(Entity* e, Coords32* c, u8 life);
ElementEffect* CreateFlameEffect(Entity* e, Coords32* c, u8 life);
ElementEffect* CreateIceEffect(Entity* e, Coords32* c, u8 life);

// 弱点の属性で攻撃された Entity に, その属性のエフェクトを付けて, 付けたエフェクトの 1 つを返す
// idx は sWeakElements の行, base はエフェクトを置く基準の位置 (Entity からのずれ)
// 炎のエフェクトは付けても NULL を返す, 電撃と氷のエフェクトを付けたときは Entity の無敵時間を 30 フレーム延ばす
Entity* Element_ApplyEffect(u8 idx, HitboxEntity* p, const Coords32* base) {
  ElementEffect* fx = NULL;
  Coords32 c = {
      .x = base->x,
      .y = base->y,
  };

  u8 elfx = ELFX_NONE;
  if ((p->body).hitElement == ELEMENT_THUNDER) {
    elfx = ELFX_THUNDER;
  } else if ((p->body).hitElement == ELEMENT_FLAME) {
    elfx = ELFX_FIRE;
  } else if ((p->body).hitElement == ELEMENT_ICE) {
    elfx = ELFX_ICE;
  }

  if (sWeakElements[idx][elfx] == 0) return (void*)fx;  // 弱点の属性でなければ何もしない

  // 雑魚には基準の位置のまわりに 90 フレーム, ボスには体全体に散らして 30 フレーム出す
  if (idx < 7) {
    if (elfx == ELFX_THUNDER) {
      fx = CreateThunderEffect((void*)p, &c, 90);
    } else if (elfx == ELFX_FIRE) {
      c.x += PIXEL(6), c.y -= PIXEL(12);
      fx = CreateFlameEffect((void*)p, &c, 90);
      c.x -= PIXEL(14), c.y += PIXEL(6), CreateFlameEffect((void*)p, &c, 90);
      c.x += PIXEL(16), c.y += PIXEL(8), CreateFlameEffect((void*)p, &c, 90);
      c.x -= PIXEL(10), c.y += PIXEL(2), CreateFlameEffect((void*)p, &c, 90);
    } else if (elfx == ELFX_ICE) {
      c.x += PIXEL(6), c.y -= PIXEL(12);
      fx = CreateIceEffect((void*)p, &c, 90);
      c.x -= PIXEL(14), c.y += PIXEL(6), CreateIceEffect((void*)p, &c, 90);
      c.x += PIXEL(16), c.y += PIXEL(8), CreateIceEffect((void*)p, &c, 90);
      c.x -= PIXEL(10), c.y += PIXEL(2), CreateIceEffect((void*)p, &c, 90);
    }
  } else {
    u8 lifetime = 30;
    s32 i;

    if (elfx == ELFX_THUNDER) {
      Coords32 _c;
      for (i = 0; i < (s32)ARRAY_COUNT(sThunderSpreadOffsets); i++) {
        _c.x = c.x + (sThunderSpreadOffsets[i]).x;
        _c.y = c.y + (sThunderSpreadOffsets[i]).y;
        if (fx == NULL) {
          fx = CreateThunderEffect((void*)p, &_c, lifetime);
        } else {
          CreateThunderEffect((void*)p, &_c, lifetime);
        }
      }
    } else if (elfx == ELFX_FIRE) {
      Coords32 _c;
      for (i = 0; i < (s32)ARRAY_COUNT(sFlameIceSpreadOffsets); i++) {
        _c.x = c.x + (sFlameIceSpreadOffsets[i]).x;
        _c.y = c.y + (sFlameIceSpreadOffsets[i]).y;
        _c.x += PIXEL(6), _c.y -= PIXEL(12);
        if (fx == NULL) {
          fx = CreateFlameEffect((void*)p, &_c, lifetime);
        } else {
          CreateFlameEffect((void*)p, &_c, lifetime);
        }
        _c.x -= PIXEL(14), _c.y += PIXEL(6), CreateFlameEffect((void*)p, &_c, lifetime);
        _c.x += PIXEL(16), _c.y += PIXEL(8), CreateFlameEffect((void*)p, &_c, lifetime);
        _c.x -= PIXEL(10), _c.y += PIXEL(2), CreateFlameEffect((void*)p, &_c, lifetime);
      }
    } else if (elfx == ELFX_ICE) {
      Coords32 _c;
      for (i = 0; i < (s32)ARRAY_COUNT(sFlameIceSpreadOffsets); i++) {
        _c.x = c.x + (sFlameIceSpreadOffsets[i]).x;
        _c.y = c.y + (sFlameIceSpreadOffsets[i]).y;
        _c.x += PIXEL(6), _c.y -= PIXEL(12);
        if (fx == NULL) {
          fx = CreateIceEffect((void*)p, &_c, lifetime);
        } else {
          CreateIceEffect((void*)p, &_c, lifetime);
        }
        _c.x -= PIXEL(14), _c.y += PIXEL(6), CreateIceEffect((void*)p, &_c, lifetime);
        _c.x += PIXEL(16), _c.y += PIXEL(8), CreateIceEffect((void*)p, &_c, lifetime);
        _c.x -= PIXEL(10), _c.y += PIXEL(2), CreateIceEffect((void*)p, &_c, lifetime);
      }
    }
  }

  if (fx != NULL) {
    if (elfx == ELFX_THUNDER) {
      PlaySound(SE_ELECTRIC);
      (p->body).invincibleTime += 30;
    }
    if (elfx == ELFX_FIRE) {
      PlaySound(SE_FLAME);
      return NULL;
    }
    if (elfx == ELFX_ICE) {
      PlaySound(SE_ICE_40);
      (p->body).invincibleTime += 30;
    }
  }

  return (void*)fx;
}

// Element_ApplyEffect で付けたエフェクトが消えたか (付けていない NULL も消えたとみなす)
bool32 Element_IsEffectDone(Entity* p) {
  if (p != NULL) {
    return 1 < p->mode[0];
  }
  return TRUE;
}
