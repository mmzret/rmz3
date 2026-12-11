#include "player/collision.h"

#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "world.h"

static void Player_RecordTouchedCollider(Player* z, u16 target);
static s32 Player_CalcColliderPushOutY(Player* z, s32 x, s32 y);
static TileAttr Player_TouchColliderAt(Player* z, s32 x, s32 y);
static TileAttr Player_TouchPrevColliderAt(Player* z, s32 x, s32 y);
static bool8 Player_IsAgainstCollider(Player* z, s32 x, s32 y);
static u8 Player_CheckColliderWallJump(Player* z, s32 x, s32 y);
static TileAttr Player_GetColliderAttrAt(Player* z, s32 x, s32 y);
static bool16 Player_IsInVerticallyMovingCollider(Player* z, s32 x, s32 y);

static TileAttr Player_PushOutOfColliderX(Player* z, s32 x, s32 y, Coords32* c);
static TileAttr Player_PushOutOfColliderXY(Player* z, s32 x, s32 y, Coords32* c);

/**
 * @brief ゼロが壁 (地形と Collider) にめり込んでいたら横に押し出す
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param backSide FALSE なら前側の端, TRUE なら後ろ側の端で調べる
 * @return 押し出したときのタイルまたは Collider の attr, 押し出さなければ 0
 */
// 残差は 333/333 命令, ZERO_B4(z) を 2 回使うと z + 0xB4 をスタックに置いて使い回す (原典は colliderCount と prevCoord をそれぞれ z からの定数で引く), 2 つ目のループの終了判定 (原典は count を求めた合流点ですぐ count << 16 を作ってスタックに置き, (i+1) << 16 と比べる), r5/r6, r9/r10 の入れ替え
// Tier A は試済 (x の 1 式化, attr を 1 変数に, 形を shape に受ける, SOFT/ANT を別々に continue, count の if 連鎖と既定値先置きと三項演算子 1 式, 範囲条件の && 化, ループ 2 の別カウンタ, IS_SOFT_PLATFORM で書き直し, prevCoord を先頭でポインタに取る), 未: Tier C
NON_MATCH TileAttr Player_PushOutOfWall(Player* z, const Rect* p, bool8 backSide) {
#ifdef NONMATCHING_C
  TileAttr attr;
  s32 x;
  s32 y[3];
  u16 i;
  u16 count;
  TileAttr result = 0;

  Player_ClampToBounds(z, p, FALSE);

  // 調べる面 (前の面か後ろの面) の x と, 中央, 頭, 足元の y
  if (z->flags & X_FLIP) {
    if (!backSide) {
      x = z->pos.x - p->x + (p->w >> 1);
    } else {
      x = z->pos.x - p->x - (p->w >> 1);
    }
  } else {
    if (!backSide) {
      x = z->pos.x + p->x - (p->w >> 1);
    } else {
      x = z->pos.x + p->x + (p->w >> 1);
    }
  }
  y[0] = z->pos.y + p->y;
  y[1] = z->pos.y + p->y - (p->h >> 1);
  y[2] = z->pos.y + p->y + (p->h >> 1);

  // Collider にめり込んでいたら押し出す (すり抜け床は除く, 後ろの面は足元を見ない)
  // 壁ずり中と中央の点は横に, それ以外は横か縦に押し出す
  if (ZERO_B4(z)->colliderCount != 0) {
    for (i = 0; i < (3 - backSide); i++) {
      attr = Player_TouchColliderAt(z, x, y[i]);
      if (!IS_SOFT_PLATFORM(attr) && (attr != 0)) {
        Coords32 d;
        if (z->mode[1] == ZERO_WALL) {
          result = Player_PushOutOfColliderX(z, x, y[i], &d);
        } else if (i == 0) {
          result = Player_PushOutOfColliderX(z, x, y[i], &d);
        } else {
          result = Player_PushOutOfColliderXY(z, x, y[i], &d);
        }
        if (result != 0) {
          x += d.x;
          y[0] += d.y;
          y[1] += d.y;
          y[2] += d.y;
        }
      }
    }
  }

  // 地形を何点見るか, 前のフレームの足元がブロックなら坂を上りかけているとき以外はブロック扱い,
  // 坂のときは, 坂が調べる面の側へ上っていれば足元を見ない
  attr = GetTileAttr(ZERO_B4(z)->prevCoord.x, y[2]);
  if ((attr & 0xF) == SHAPE_BLOCK) {
    attr = GetTileAttr(z->pos.x, y[2] - PIXEL(4));
    if (((((attr & 0xF) != SHAPE_SLOPE2) && ((attr & 0xF) != SHAPE_SLOPE4)) && ((attr & 0xF) != SHAPE_SLOPE9)) && ((attr & 0xF) != SHAPE_SLOPE13)) {
      attr = SHAPE_BLOCK;
    }
  }
  if ((attr & 0xF) <= SHAPE_BLOCK) {
    count = 3;
  } else if ((attr & 0xF) <= SHAPE_SLOPE7) {
    count = ((!(z->flags & X_FLIP)) == backSide) ? 2 : 3;
  } else if ((attr & 0xF) <= SHAPE_SLOPE13) {
    count = ((!(z->flags & X_FLIP)) == backSide) ? 3 : 2;
  } else {
    count = 3;
  }

  // 地形のブロックと坂にめり込んでいたら横に押し出す
  for (i = 0; i < count; i++) {
    s32 dx;
    attr = Collision_GetAttrAtTilesOnly(x, y[i]);
    if ((attr & 0xF) == SHAPE_BLOCK) {
      if (attr & TATTR_SOFT_PLATFORM) {
        continue;
      }
      if (attr & TATTR_ANTTRAP) {
        continue;
      }
      if (z->flags & X_FLIP) {
        if (backSide) {
          dx = Collision_PushOutRightTilesOnly(x, y[i]);
        } else {
          dx = Collision_PushOutLeftTilesOnly(x, y[i]);
        }
      } else {
        if (backSide) {
          dx = Collision_PushOutLeftTilesOnly(x, y[i]);
        } else {
          dx = Collision_PushOutRightTilesOnly(x, y[i]);
        }
      }
    } else {
      // 坂は, 坂の向きと面が中央のどちら側にあるかで押し出す向きを決め, 中央側の隣のタイルが空いているときだけ押し出す
      if ((attr & 0xF) == SHAPE_EMPTY) {
        continue;
      }
      if ((attr & 0xF) > SHAPE_SLOPE13) {
        continue;
      }
      if ((attr & 0xF) <= SHAPE_SLOPE7) {
        if (z->pos.x <= x) {
          continue;
        }
        if (GetTileAttr(x + PIXEL(16), y[i]) != 0) {
          continue;
        }
        dx = Collision_PushOutRightTilesOnly(x, y[i]);
      } else {
        if (z->pos.x >= x) {
          continue;
        }
        if (GetTileAttr(x - PIXEL(16), y[i]) != 0) {
          continue;
        }
        dx = Collision_PushOutLeftTilesOnly(x, y[i]);
      }
    }
    z->pos.x += dx;
    x += dx;
    result = attr;
  }
  return result;
#else
  INCFUNC("asm/func/Player_PushOutOfWall.inc");
#endif
}

/**
 * @brief 足元が床 (Collider, 地形のブロックと坂) にめり込んでいたら上に押し出す
 * @details 地上では下り坂についていくため, 5 ピクセル下までの床に吸い付く
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param inAir 空中から着地するところなら TRUE, すり抜け床に乗るのはこのときだけ
 * @return 押し出した (乗った) 床の attr, なければ 0
 * @note 0x08025D3C
 */
// 残差は 571/575 命令, 最初の Collider のループで原典はすり抜け床の形 (attr & 0xF が 1..14) を inAir の判定のあとにもう一度調べる (IS_SOFT_PLATFORM を || の中で 2 回使った名残に見える), ほかはレジスタの入れ替わり
// 効いたもの: prevCoord を関数の先頭でポインタに取る, pushedOut の if/else の向き, 形の 0 と 14 以上の判定を別の if に, 砂地獄の判定をまとめる, Tier A の残り: ループ 1 の条件の書き方
// 試済 (悪化): IS_SOFT_PLATFORM(attr) && !inAir を別の if に分ける形は 584 命令 (2 回目の判定で 0x8000 も調べ直す, 原典は形だけ), IS_SOFT_PLATFORM の引数に Player_TouchPrevColliderAt を直接書くと呼び出しが増えて 616 命令
NON_MATCH TileAttr Player_PushOutOfFloor(Player* z, const Rect* p, bool8 inAir) {
#ifdef NONMATCHING_C
  s32 x[3];
  u16 i;
  TileAttr attr;
  s32 dy;
  TileAttr retval = 0;
  s32 y;
  const Coords32* prev = &ZERO_B4(z)->prevCoord;

  // 足元の中央と両端
  x[0] = z->pos.x;
  if (z->flags & X_FLIP) {
    x[1] = x[0] - p->x + (p->w >> 1);
    x[2] = x[0] - p->x - (p->w >> 1);
  } else {
    x[1] = x[0] + p->x - (p->w >> 1);
    x[2] = x[0] + p->x + (p->w >> 1);
  }
  y = z->pos.y + p->y + (p->h >> 1);

  // Collider にめり込んでいたら上に押し出す
  // すり抜け床には, 空中から来て, すり抜け中でもなく前のフレームで中にいなかったときだけ乗る
  if (ZERO_B4(z)->colliderCount != 0) {
    for (i = 0; i < 3; i++) {
      attr = Player_TouchColliderAt(z, x[i], y);
      if (IS_SOFT_PLATFORM(attr)) {
        TileAttr prevAttr;
        if (!inAir || ZERO_B4(z)->softPlatform) {
          continue;
        }
        prevAttr = Player_TouchPrevColliderAt(z, x[i] + (prev->x - z->pos.x), (prev->y - z->pos.y) + y + 1);
        if (IS_SOFT_PLATFORM(prevAttr)) {
          continue;
        }
      }
      if (attr != 0) {
        Coords32 d;
        retval = Player_PushOutOfColliderY(z, x[i], y, &d);
        if (retval != 0) {
          // 両端とも地形のブロックに掛かっていなければ, Collider の上に立って終わり
          if (((GetTileAttr(x[1], y) & 0xF) != SHAPE_BLOCK) && ((GetTileAttr(x[2], y) & 0xF) != SHAPE_BLOCK)) {
            return retval;
          }
          y += d.y;
        }
      }
    }
  }

  attr = Collision_GetAttrAtTilesOnly(x[0], y);
  if (attr & TATTR_ANTTRAP) {
    // ライトボディなら空中から砂地獄に降りても沈まない (前のフレームで砂地獄にいなければ)
    if (!inAir || (BODY(z) != BODY_CHIP_LIGHT) || (Collision_GetAttrAtTilesOnly(prev->x, prev->y) & TATTR_ANTTRAP)) {
      return attr;
    }
  }

  if (inAir) {
    // 空中: 足元の中央が床に入っていれば上に押し出して着地する
    // すり抜け床は, 前のフレームで中におらず, 押し出した先より 7 ピクセル以上下にいなかったときだけ
    attr = Collision_GetAttrAtTilesOnly(z->pos.x, y);
    dy = Collision_PushOutUpTilesOnly(z->pos.x, y);
    if (IS_SOFT_PLATFORM(attr)) {
      TileAttr prevAttr = Collision_GetAttrAtTilesOnly(prev->x, prev->y + p->y + (p->h >> 1));
      if (IS_SOFT_PLATFORM(prevAttr)) {
        return 0;
      }
      if (prev->y > z->pos.y + dy + PIXEL(7)) {
        return 0;
      }
    }
    if (attr == TILE_LADDER_FLOOR) {
      z->pos.y += dy;
      return attr;
    }
    if (((attr & 0xF) >= SHAPE_BLOCK) && ((attr & 0xF) <= SHAPE_SLOPE13)) {
      z->pos.y += dy;
      return attr;
    }
  } else {
    // 地上: 下り坂についていくため, 足元の中央から 5 ピクセル下までの床に吸い付く
    // Collider に押し出されたフレームは, 吸い付く先の両端に Collider があれば吸い付かない
    attr = Collision_GetAttrAtTilesOnly(z->pos.x, y);
    if (!IS_SOFT_PLATFORM(attr) || ZERO_B4(z)->onGround) {
      dy = Collision_PushOutUpTilesOnly(z->pos.x, y + PIXEL(5));
      if (dy < 0) {
        if (ZERO_B4(z)->pushedOut) {
          if (!IS_SOFT_PLATFORM(attr)) {
            s32 y2 = y + dy + PIXEL(5);
            if ((Player_GetColliderAttrAt(z, x[1], y2) == 0) && (Player_GetColliderAttrAt(z, x[2], y2) == 0)) {
              z->pos.y += PIXEL(5) + dy;
              return attr;
            }
          }
        } else {
          z->pos.y += PIXEL(5) + dy;
          return attr;
        }
      }
    }
  }

  // 中央で決まらなければ両端を見る
  for (i = 1; i < 3; i++) {
    u32 shape;
    attr = Collision_GetAttrAtTilesOnly(x[i], y);
    shape = attr & 0xF;
    if (shape == SHAPE_EMPTY) {
      continue;
    }
    if (shape > SHAPE_SLOPE13) {
      continue;
    }
    // ブロックなら上に押し出す, すり抜け床は空中から上に乗ったときだけ
    if (shape == SHAPE_BLOCK) {
      if (attr & TATTR_SOFT_PLATFORM) {
        TileAttr prevAttr;
        if (!inAir) {
          continue;
        }
        prevAttr = Collision_GetAttrAtTilesOnly(x[i] + (prev->x - z->pos.x), (prev->y - z->pos.y) + y);
        if (IS_SOFT_PLATFORM(prevAttr)) {
          continue;
        }
        if (prev->y > ((y + 1) & 0xFFFFF000) - 1) {
          continue;
        }
      }
      dy = Collision_PushOutUpTilesOnly(x[i], y);
      if (dy < 0) {
        z->pos.y += dy;
        y += dy;
        retval = attr;
      }
      continue;
    }

    // 坂, すり抜け床の坂が上にも続いていれば乗らない
    if (IS_SOFT_PLATFORM(attr) && IS_SOFT_PLATFORM(GetTileAttr(x[i], y - PIXEL(16)))) {
      continue;
    }
    // 端が中央より前か後ろかと坂の向きで, 坂のどちらの端の高さに合わせるかを決める
    // 坂が中央側へ下っていれば 5 ピクセル下まで吸い付き, 上っていれば隣のタイルが空いているときだけ押し出す
    if (x[i] > z->pos.x) {
      if ((attr & 0xF) <= SHAPE_SLOPE7) {
        dy = Collision_PushOutUpTilesOnly(x[i] & 0xFFFFF000, y + PIXEL(5));
        if (dy < 0) {
          z->pos.y += PIXEL(5) + dy;
          return attr;
        }
      } else {
        if (GetTileAttr(x[i] - PIXEL(16), y) == 0) {
          dy = Collision_PushOutUpTilesOnly(x[i] & 0xFFFFF000, y);
          if (dy <= 0) {
            z->pos.y += dy;
            return attr;
          }
        }
      }
    } else {
      if ((attr & 0xF) > SHAPE_SLOPE7) {
        dy = Collision_PushOutUpTilesOnly(x[i] | 0xFFF, y + PIXEL(5));
        if (dy < 0) {
          z->pos.y += PIXEL(5) + dy;
          return attr;
        }
      } else {
        if (GetTileAttr(x[i] + PIXEL(16), y) == 0) {
          dy = Collision_PushOutUpTilesOnly(x[i] | 0xFFF, y);
          if (dy <= 0) {
            z->pos.y += dy;
            return attr;
          }
        }
      }
    }
  }
  return retval;
#else
  INCFUNC("asm/func/Player_PushOutOfFloor.inc");
#endif
}

/**
 * @brief 天井 (Collider か地形のブロック) にめり込んでいたら下に押し出す
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 押し出した天井の attr, 押し出さなければ 0
 */
TileAttr Player_PushOutOfCeiling(Player* z, const Rect* p, bool8 _) {
  TileAttr retval = 0;
  TileAttr attr;
  u16 i;
  s32 x[2];
  s32 y = z->pos.y + p->y - (p->h >> 1);

  if (z->flags & X_FLIP) {
    x[0] = z->pos.x - p->x + (p->w >> 1);
    x[1] = z->pos.x - p->x - (p->w >> 1);
  } else {
    x[0] = z->pos.x + p->x - (p->w >> 1);
    x[1] = z->pos.x + p->x + (p->w >> 1);
  }

  if (ZERO_B4(z)->colliderCount != 0) {
    for (i = 0; i < 2; i++) {
      attr = Player_TouchColliderAt(z, x[i], y);
      if (((attr & TATTR_SOFT_PLATFORM) == 0) || ((attr & 0xF) == 0) || ((attr & 0xF) > 0xE)) {
        Coords32 d;
        attr = Player_PushOutOfColliderY(z, x[i], y, &d);
        if (attr != 0) {
          x[0] += d.x;
          x[1] += d.x;
          y += d.y;
          retval = attr;
        }
      }
    }
  }

  for (i = 0; i < 2; i++) {
    attr = GetTileAttr(x[i], y);
    if ((attr & TATTR_ANTTRAP) == 0) {
      if ((attr & 0xF) == SHAPE_BLOCK) {
        if ((attr & TATTR_SOFT_PLATFORM) == 0) {
          s32 dy = Collision_PushOutDownTilesOnly(x[i], y);
          z->pos.y += dy;
          y += dy;
          retval = attr;
        }
      }
    }
  }
  return retval;
}

/**
 * @brief はしごにつかまっているとき, 頭の上に天井 (Collider か地形のブロック) があるか調べる
 * @details 地形のブロックでは押し出す量も計算するが, 使わずに捨てるのでプレイヤーは動かない
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 天井の attr, 0 以外なら天井に当たった
 * @note 0x08026358
 */
TileAttr Player_CheckCeilingOnLadder(Player* z, const Rect* p, bool8 _) {
  TileAttr attr;
  u16 i;
  s32 x[2];
  const s32 y = z->pos.y + p->y - (p->h >> 1);

  if (z->flags & X_FLIP) {
    x[0] = z->pos.x - p->x + (p->w >> 1);
    x[1] = z->pos.x - p->x - (p->w >> 1);
  } else {
    x[0] = z->pos.x + p->x - (p->w >> 1);
    x[1] = z->pos.x + p->x + (p->w >> 1);
  }

  if (ZERO_B4(z)->colliderCount != 0) {
    for (i = 0; i < 2; i++) {
      attr = Player_TouchColliderAt(z, x[i], y);
      if (((attr & TATTR_SOFT_PLATFORM) == 0) || ((attr & 0xF) == 0) || ((attr & 0xF) > 0xE)) {
        if (attr != 0) {
          return attr;
        }
      }
    }
  }

  for (i = 0; i < 2; i++) {
    attr = GetTileAttr(x[i], y);
    if ((attr & TATTR_ANTTRAP) == 0) {
      if ((attr & 0xF) == SHAPE_BLOCK) {
        if ((attr & TATTR_SOFT_PLATFORM) == 0) {
          Collision_PushOutDownTilesOnly(x[i], y);
          return attr;
        }
      }
    }
  }
  return 0;
}

/**
 * @brief ゼロの体の中心の TileAttr を返す
 * @details その前に, 中心が Collider にめり込んでいれば縦に押し出し, ブロックにめり込んでいれば下に押し出す
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 体の中心のタイルの attr
 */
TileAttr Player_GetAttrAtCenter(Player* z, const Rect* p, bool8 _) {
  TileAttr attr;
  Coords32 c;
  u32 shape;

  const s32 y = z->pos.y + p->y - (p->h >> 1);  // Zero's center Y
  if (ZERO_B4(z)->colliderCount != 0) {
    TileAttr attr = Player_TouchColliderAt(z, z->pos.x, y);
    if (((attr & TATTR_SOFT_PLATFORM) == 0) || ((attr & 0xF) == 0) || ((attr & 0xF) > 0xE)) {
      Player_PushOutOfColliderY(z, z->pos.x, y, &c);
    }
  }

  attr = GetTileAttr(z->pos.x, y);
  shape = attr & 0xF;

  // めり込んでる?(すり抜け床と重なってる場合は除く)
  if ((shape == SHAPE_BLOCK) && ((attr & TATTR_SOFT_PLATFORM) == 0)) {
    z->pos.y += Collision_PushOutDownTilesOnly(z->pos.x, y);
  }
  return attr;
}

/**
 * @brief 足元に立てる床 (Collider, 砂地獄, 地形のブロックと坂) があるか調べ, その attr を返す (プレイヤーは動かさない)
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param centerOnly TRUE なら足元の中心の地形だけを見る
 * @return 立っている床の attr, 床がなければ 0 (centerOnly ではすり抜け床も 0)
 */
TileAttr Player_GetFloorAttr(Player* z, const Rect* p, bool8 centerOnly) {
  TileAttr attr;
  u16 shape;
  u8 i;
  s32 x[3];
  const s32 y = z->pos.y + p->y + (p->h >> 1) + 1;

  // 足元の中央の地形だけを見る
  if (centerOnly) {
    attr = Collision_GetAttrAtTilesOnly(z->pos.x, y);
    if (attr & TATTR_SOFT_PLATFORM) {
      return 0;
    }
    return attr;
  }

  // 足元の両端と中央
  if (z->flags & X_FLIP) {
    x[0] = z->pos.x - p->x - (p->w >> 1);
    x[1] = z->pos.x - p->x + (p->w >> 1);
  } else {
    x[0] = z->pos.x + p->x - (p->w >> 1);
    x[1] = z->pos.x + p->x + (p->w >> 1);
  }
  x[2] = z->pos.x;

  // Collider に乗っていればそれが床
  if (ZERO_B4(z)->colliderCount != 0) {
    for (i = 0; i < 3; i++) {
      attr = Player_TouchColliderAt(z, x[i], y);
      if (attr != 0) {
        return attr;
      }
    }
  }

  // 両端のどちらかが砂地獄の中なら, それが床
  for (i = 0; i < 2; i++) {
    attr = Collision_GetAttrAtTilesOnly(x[i], y - 1);
    if (attr & TATTR_ANTTRAP) {
      return attr;
    }
  }

  // 中央の真下が地形の中なら, それが床 (はしごの中は床ではない)
  if (Collision_PushOutUpTilesOnly(x[2], y) < 0) {
    attr = Collision_GetAttrAtTilesOnly(x[2], y);
    if (attr == TILE_LADDER) {
      return 0;
    }
    return attr;
  }

  // 中央が床の外でも, 端がブロックに掛かっているか, 坂の上端に掛かっていれば立てる
  attr = GetTileAttr(x[0], y);
  if (attr != 0) {
    shape = attr & 0xF;
    if (shape == SHAPE_BLOCK) {
      return attr;
    }
    if (Collision_GetAttrAtTilesOnly(x[2], y) == 0) {
      if ((shape >= SHAPE_SLOPE2) && (shape <= SHAPE_SLOPE7)) {
        if (GetTileAttr(x[0] + PIXEL(16), y) == 0) {
          if (Collision_PushOutUpTilesOnly((x[0] & 0xFFFFF000) + 0xFFF, y) <= 0) {
            return attr;
          }
        }
      } else if ((shape >= SHAPE_SLOPE8) && (shape <= SHAPE_SLOPE13)) {
        if (Collision_PushOutUpTilesOnly((x[0] & 0xFFFFF000) + 0xFFF, y + PIXEL(5)) < 0) {
          return attr;
        }
      }
    }
  }

  attr = GetTileAttr(x[1], y);
  if (attr == 0) {
    return 0;
  }
  shape = attr & 0xF;
  if (shape == SHAPE_BLOCK) {
    return attr;
  }
  if (Collision_GetAttrAtTilesOnly(x[2], y) != 0) {
    return 0;
  }
  if ((shape >= SHAPE_SLOPE8) && (shape <= SHAPE_SLOPE13)) {
    if (GetTileAttr(x[1] - PIXEL(16), y) != 0) {
      return 0;
    }
    if (Collision_PushOutUpTilesOnly(x[1] & 0xFFFFF000, y) > 0) {
      return 0;
    }
    return attr;
  } else if ((shape >= SHAPE_SLOPE2) && (shape <= SHAPE_SLOPE7)) {
    if (Collision_PushOutUpTilesOnly(x[1] & 0xFFFFF000, y + PIXEL(5)) < 0) {
      return attr;
    }
  }
  return 0;
}

/**
 * @brief 足元がすり抜け床か調べる
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 0: すり抜け床ではない, 1: 地形のすり抜け床, 2: Collider のすり抜け床
 */
TileAttr Player_IsOnSoftPlatform(Player* z, const Rect* p, bool8 _) {
  s32 i;
  s32 x[3];
  s32 y;
  TileAttr attr;
  TileAttr result = 0;

  // 足元の両端と中央
  if (z->flags & X_FLIP) {
    x[0] = z->pos.x - p->x + (p->w >> 1);
    x[1] = z->pos.x - p->x - (p->w >> 1);
  } else {
    x[0] = z->pos.x + p->x - (p->w >> 1);
    x[1] = z->pos.x + p->x + (p->w >> 1);
  }
  x[2] = z->pos.x;
  y = z->pos.y + p->y + (p->h >> 1) + 1;

  // Collider のすり抜け床に乗っていれば 2, ほかの Collider に乗っていれば 0
  for (i = 0; i < 3; i++) {
    attr = Player_TouchColliderAt(z, x[i], y);
    if (IS_SOFT_PLATFORM(attr)) {
      return 2;
    }
    if ((attr & 0xF) != 0) {
      return 0;
    }
  }

  // 足元の地形がすり抜け床だけなら 1, すり抜け床でない地形があれば 0
  for (i = 0; i < 3; i++) {
    attr = GetTileAttr(x[i], y);
    if (attr != 0) {
      if (IS_SOFT_PLATFORM(attr)) {
        result = 1;
      } else {
        return 0;
      }
    }
  }
  return result;
}

/**
 * @brief 壁ずりできるか (前に入力していて, 前に壁がある)
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 壁ずりできるなら TRUE
 */
bool8 Player_CanWallSlide(Player* z, const Rect* p, bool8 _) {
  if (Player_IsForwardPressed(z, p, _) && Player_IsAgainstWall(z, p, _)) {
    return TRUE;
  }
  return FALSE;
}

/**
 * @brief 向いている方向に十字キーを入れているか
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 入れていて, はちみつを食らっていなければ TRUE
 * @note 0x08026824
 */
bool8 Player_IsForwardPressed(Player* z, const Rect* p, bool8 _) {
  if (z->flags & X_FLIP) {
    if (!(((ZERO_B4(z)->input).pad) & PAD_RIGHT)) {
      return FALSE;
    }
  } else {
    if (!(((ZERO_B4(z)->input).pad) & PAD_LEFT)) {
      return FALSE;
    }
  }
  if (ZERO_B4(z)->globbed) {
    return FALSE;
  }
  return TRUE;
}

/**
 * @brief 前の面が壁 (地形のブロックか Collider) に接しているか
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 足元, 中央, 頭のどこかが壁に接していれば TRUE
 */
bool8 Player_IsAgainstWall(Player* z, const Rect* p, bool8 _) {
  s32 x, y;
  TileAttr mask;

  // 無敵中はトゲの壁にも接していることにする
  if ((z->body).invincibleTime != 0) {
    mask = 0x880F;
  } else {
    mask = 0x881F;
  }

  // 前の面の 1 ピクセル外側
  if (z->flags & X_FLIP) {
    x = z->pos.x - p->x + (p->w >> 1) + 1;
  } else {
    x = z->pos.x + p->x - (p->w >> 1) - 1;
  }

  // 足元
  y = z->pos.y + p->y + (p->h >> 1) - PIXEL(2);
  if (Player_IsAgainstCollider(z, x, y)) {
    return TRUE;
  }
  if ((GetTileAttr(x, y) & mask) == 1) {
    // 原典でも左右とも同じ位置を見ていて, ブロックの中なので 0 にはならない
    if (z->flags & X_FLIP) {
      if (GetTileAttr(x, y) == 0) {
        return TRUE;
      }
    } else {
      if (GetTileAttr(x, y) == 0) {
        return TRUE;
      }
    }
  }

  // 中央
  y = z->pos.y + p->y;
  if (Player_IsAgainstCollider(z, x, y)) {
    return TRUE;
  }
  if ((GetTileAttr(x, y) & mask) == 1) {
    return TRUE;
  }

  // 頭
  y = z->pos.y + p->y - (p->h >> 1);
  if (Player_IsAgainstCollider(z, x, y)) {
    return TRUE;
  }
  if ((GetTileAttr(x, y) & mask) == 1) {
    return TRUE;
  }
  return FALSE;
}

/**
 * @brief 空中で, 壁蹴りできる壁が近くにあるか調べる
 * @details 空中でジャンプが押されたときに呼ばれ, 戻り値で向きを決める
 * @param z プレイヤー
 * @param p 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 0: 壁がない, 1: 左向きで壁蹴りする, 2: 右向きで壁蹴りする
 */
// 残差はレジスタの割り当てだけ (命令は 256 個で並びも同じ), 原典は front=r4, back=r5, y=r6, z=r7, こちらは y=r4, z=r5, front=r6, back=r7
// Tier A は試済 (戻り値の三項演算子は悪化, mask の if/else で上部は一致), Tier C は宣言順と y を区間ごとの変数に分けるのを試済, 未: 参照回数を変える書き方
NON_MATCH u8 Player_CheckWallJump(Player* z, const Rect* p, bool8 _) {
#ifdef NONMATCHING_C
  s32 front, back, y;
  TileAttr mask;
  u8 dir;

  if (ZERO_B4(z)->globbed) {
    return 0;
  }

  if ((z->body).invincibleTime != 0) {
    mask = 0x880F;
  } else {
    mask = 0x881F;
  }

  if (z->flags & X_FLIP) {
    front = z->pos.x - p->x + (p->w >> 1) + PIXEL(8);
    back = z->pos.x - p->x - (p->w >> 1) - PIXEL(8);
  } else {
    front = z->pos.x + p->x - (p->w >> 1) - PIXEL(8);
    back = z->pos.x + p->x + (p->w >> 1) + PIXEL(8);
  }

  // 足元
  y = z->pos.y + p->y + (p->h >> 1) - PIXEL(2);
  dir = Player_CheckColliderWallJump(z, front, y);
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(front, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      if (GetTileAttr(front - PIXEL(16), y) == 0) {
        return 2;
      }
    } else {
      if (GetTileAttr(front + PIXEL(16), y) == 0) {
        return 1;
      }
    }
  }
  dir = Player_CheckColliderWallJump(z, back, y);
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(back, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      if (GetTileAttr(back + PIXEL(16), y) == 0) {
        return 1;
      }
    } else {
      if (GetTileAttr(back - PIXEL(16), y) == 0) {
        return 2;
      }
    }
  }

  // 中央
  y = z->pos.y + p->y;
  dir = Player_CheckColliderWallJump(z, front, y);
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(front, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      return 2;
    } else {
      return 1;
    }
  }
  dir = Player_CheckColliderWallJump(z, back, y);
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(back, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      return 1;
    } else {
      return 2;
    }
  }

  // 頭
  y = z->pos.y + p->y - (p->h >> 1);
  dir = Player_CheckColliderWallJump(z, front, y + PIXEL(2));
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(front, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      return 2;
    } else {
      return 1;
    }
  }
  dir = Player_CheckColliderWallJump(z, back, y + PIXEL(2));
  if (dir != 0) {
    return dir;
  }
  if ((GetTileAttr(back, y) & mask) == 1) {
    if (z->flags & X_FLIP) {
      return 1;
    } else {
      return 2;
    }
  }
  return 0;
#else
  INCFUNC("asm/func/Player_CheckWallJump.inc");
#endif
}

/**
 * @brief はしごを上っている途中で, 上り続けられるか調べる
 * @details はしごがないときは前のフレームの位置がはしごの上端かも調べるが, 結果によらず 3 を返す
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 1: はしごが続く, 2: はしごの上端, 3: はしごがない (上りきった)
 */
u8 Player_TryContinueLadderUp(Player* z, const Rect* range, bool8 _) {
  TileAttr attr = GetTileAttr(z->pos.x, z->pos.y + range->y);
  if (attr == TILE_LADDER) {
    return 1;
  }
  if (attr == TILE_LADDER_FLOOR) {
    return 2;
  }

  {
    const Coords32* prev = &ZERO_B4(z)->prevCoord;
    attr = GetTileAttr(prev->x, prev->y + range->y);
    if (attr == TILE_LADDER_FLOOR) {
      return 3;
    }
  }
  return 3;
}

/**
 * @brief はしごにつかまって上り始められるか調べる
 * @details 前後に少しずれた位置ではしごが見つかれば, そこへ X 座標を合わせる
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 0: つかまれない, 1: はしごにつかまる, 2: はしごの上端につかまる
 */
u8 Player_TryLadderUp(Player* z, const Rect* range, bool8 _) {
  const s32 y = z->pos.y + range->y;

  // Check 1
  {
    TileAttr attr = GetTileAttr(z->pos.x, y);
    if (attr == TILE_LADDER) {
      return 1;
    }
    if (attr == TILE_LADDER_FLOOR) {
      return 2;
    }
  }

  // Check 2
  {
    s32 x = (z->flags & X_FLIP) ? (z->pos.x + PIXEL(5)) : (z->pos.x - PIXEL(5));
    TileAttr attr = GetTileAttr(x, y);
    if (attr == TILE_LADDER) {
      z->pos.x = x;
      return 1;
    }
    if (attr == TILE_LADDER_FLOOR) {
      z->pos.x = x;
      return 2;
    }
  }

  // Check 3
  {
    s32 x = (z->flags & X_FLIP) ? (z->pos.x - PIXEL(2)) : (z->pos.x + PIXEL(2));
    TileAttr attr = GetTileAttr(x, y);
    if (attr == TILE_LADDER) {
      z->pos.x = x;
      return 1;
    }
    if (attr == TILE_LADDER_FLOOR) {
      z->pos.x = x;
      return 2;
    }
  }

  return 0;
}

/**
 * @brief はしごにつかまった状態で, さらに下りられるか調べる
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 0: 下りられない, 1: はしごが続く, 2: はしごの上端, 3: 足元が地面 (はしごを降りきった)
 */
u8 Player_TryContinueLadderDown(Player* z, const Rect* range, bool8 _) {
  TileAttr attr = Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y + range->y + (range->h >> 1) + 1);
  if (attr != TILE_LADDER_FLOOR) {
    if ((z->mode[1] == ZERO_LADDER) && (((attr & 0xF) >= SHAPE_BLOCK) && ((attr & 0xF) <= SHAPE_SLOPE13))) {
      return 3;
    }

    attr = GetTileAttr(z->pos.x, z->pos.y + range->y);
    if (attr == TILE_LADDER) {
      return 1;
    }
    if (attr != TILE_LADDER_FLOOR) {
      return 0;
    }
  }
  return 2;
}

/**
 * @brief 立っている状態から, 足元のはしごを下り始められるか調べる
 * @details 前後に少しずれた位置ではしごの上端が見つかれば, そこへ X 座標を合わせる
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param _ 使わない
 * @return 0: 下りられない, 2: 下り始められる
 */
// 残差は 2, 3 回目の GetTileAttr の比較のみ (目標は lsrs で 0x800E と比較, こちらは lsls だけで 0x800E0000 と比較), 目標では値が 2 か所以上から使われていたと見られる
//   形の似た一致済みの Player_TryLadderUp は各判定で TILE_LADDER と TILE_LADDER_FLOOR の 2 つと比べるので値が 2 回使われ lsrs が残る, Down は比べる相手が 1 つなのに 2, 3 回目だけ lsrs が残っている (Up から写して片方の比較を消した跡と見ている)
// Tier A は試済 (戻り値を直接比較, 最後の比較を 1 か所にまとめる, 早期リターンを並べる, u32 の変数, attr を 1 つの変数で使い回す, 判定ごとの変数の共有の組み合わせ 5 通り (どれも 75 命令), はしご床の判定を static inline にするのは悪化)
// 未: 2, 3 回目にもう 1 つ比較があって消える形 (はしごなら何もしない分岐など), Tier B-C
NON_MATCH u8 Player_TryLadderDown(Player* z, const Rect* range, bool8 _) {
#ifdef NONMATCHING_C
  const s32 y = z->pos.y + range->y + (range->h >> 1) + 1;

  // 足元が Collider なら下りられない
  {
    TileAttr attr = Player_TouchColliderAt(z, z->pos.x, y);
    if ((attr & 0x0F) != 0) {
      return 0;
    }
  }

  // Check 1
  {
    TileAttr attr = GetTileAttr(z->pos.x, y);
    if (attr == TILE_LADDER_FLOOR) {
      return 2;
    }
  }

  // Check 2
  {
    s32 x = (z->flags & X_FLIP) ? (z->pos.x + PIXEL(5)) : (z->pos.x - PIXEL(5));
    TileAttr attr = GetTileAttr(x, y);
    if (attr == TILE_LADDER_FLOOR) {
      z->pos.x = x;
      return 2;
    }
  }

  // Check 3
  {
    s32 x = (z->flags & X_FLIP) ? (z->pos.x - PIXEL(2)) : (z->pos.x + PIXEL(2));
    TileAttr attr = GetTileAttr(x, y);
    if (attr == TILE_LADDER_FLOOR) {
      z->pos.x = x;
      return 2;
    }
  }

  return 0;
#else
  INCFUNC("asm/func/Player_TryLadderDown.inc");
#endif
}

/**
 * @brief プレイヤーが移動できる範囲 (boundsX, boundsY) を設定する
 * @param p プレイヤー
 * @param left 左端
 * @param top 上端
 * @param right 右端
 * @param bottom 下端
 */
void Player_SetBounds(Player* p, s32 left, s32 top, s32 right, s32 bottom) {
  (ZERO_B4(p)->boundsX).min = left;
  (ZERO_B4(p)->boundsX).max = right;
  (ZERO_B4(p)->boundsY).min = top;
  (ZERO_B4(p)->boundsY).max = bottom;
}

/**
 * @brief プレイヤーが bounds の外に出ないように押し戻す
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @param checkCollider TRUE なら, 押し戻した側の反対に Collider があるかも調べる
 * @return checkCollider が TRUE で, bounds と Collider に挟まれていれば TRUE
 */
// 残差はレジスタの割り当てだけ (168 命令で並びも同じ), 原典は x1=r4, x2=r5, z=r6, range=r7, こちらは z=r4, range=r5, x2=r6, x1=r7
// Tier A は試済 (外側 1 ピクセルと bounds の比較の向きで命令列が一致), Tier C は x1/x2 を分岐ごとに代入するのと関数の先頭で宣言するのを試済, 未: 参照回数を変える書き方
NON_MATCH bool8 Player_ClampToBounds(Player* z, const Rect* range, bool8 checkCollider) {
#ifdef NONMATCHING_C
  if ((ZERO_B4(z)->boundsX).min < (ZERO_B4(z)->boundsX).max) {
    s32 x1, x2;
    // 体の左端と右端の, 座標からのずれ
    if (z->flags & X_FLIP) {
      x1 = -range->x - (range->w >> 1);
      x2 = -range->x + (range->w >> 1);
    } else {
      x1 = range->x - (range->w >> 1);
      x2 = range->x + (range->w >> 1);
    }

    // bounds の左端より左に行かないようにする, 左の面の 1 ピクセル外側が bounds の外で, 右に Collider があれば挟まれている
    if ((ZERO_B4(z)->boundsX).min > z->pos.x + x1) {
      z->pos.x = (ZERO_B4(z)->boundsX).min - x1 + 1;
    }
    if (checkCollider && ((ZERO_B4(z)->boundsX).min > z->pos.x + x1 - 1)) {
      if (Player_TouchColliderAt(z, z->pos.x + x2, z->pos.y + range->y + (range->h >> 1)) != 0) {
        return TRUE;
      }
      if (Player_TouchColliderAt(z, z->pos.x + x2, z->pos.y + range->y - (range->h >> 1)) != 0) {
        return TRUE;
      }
    }

    // bounds の右端より右に行かないようにする, 右の面の 1 ピクセル外側が bounds の外で, 左に Collider があれば挟まれている
    if ((ZERO_B4(z)->boundsX).max < z->pos.x + x2) {
      z->pos.x = (ZERO_B4(z)->boundsX).max - x2 - 1;
    }
    if (checkCollider && ((ZERO_B4(z)->boundsX).max < z->pos.x + x2 + 1)) {
      if (Player_TouchColliderAt(z, z->pos.x + x1, z->pos.y + range->y + (range->h >> 1)) != 0) {
        return TRUE;
      }
      if (Player_TouchColliderAt(z, z->pos.x + x1, z->pos.y + range->y - (range->h >> 1)) != 0) {
        return TRUE;
      }
    }
  }

  // bounds の上端より上に行かないようにする, 上昇中なら落下に切り替える
  if ((ZERO_B4(z)->boundsY).min < (ZERO_B4(z)->boundsY).max) {
    if ((ZERO_B4(z)->boundsY).min > z->pos.y - range->h) {
      z->pos.y = (ZERO_B4(z)->boundsY).min + range->h;
      if ((z->mode[1] == ZERO_AIR) && (z->mode[2] == AIR_RISE)) {
        z->mode[2] = AIR_FALL;
        z->mode[3] = NORMAL_JUMP;
      }
    }
  }
  return FALSE;
#else
  INCFUNC("asm/func/Player_ClampToBounds.inc");
#endif
}

/**
 * @brief 流砂などで地形に沈んだ足元を上に押し出す
 * @details 体の中心と足元の左右の 3 か所で押し出し, 押し出したら quicksandTimer を 16 にする
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @return 常に 0
 */
u8 Player_PushOutOfQuicksand(Player* z, const Rect* range) {
  TileAttr attr;
  s32 x;
  s32 dy = Collision_PushOutUpTilesOnly(z->pos.x, z->pos.y);
  if (dy < 0) {
    z->pos.y += dy;
    ZERO_B4(z)->quicksandTimer = 0x10;
  }

  if (z->flags & X_FLIP) {
    x = (z->pos.x - range->x) + (range->w >> 1);
  } else {
    x = (z->pos.x + range->x) - (range->w >> 1);
  }
  attr = Collision_GetAttrAtTilesOnly(x, z->pos.y);
  if ((attr & 0xF) < 2) {
    dy = Collision_PushOutUpTilesOnly(x, z->pos.y);
    if (dy < 0) {
      z->pos.y += dy;
      ZERO_B4(z)->quicksandTimer = 0x10;
    }
  }

  if (z->flags & X_FLIP) {
    x = (z->pos.x - range->x) - (range->w >> 1);
  } else {
    x = (z->pos.x + range->x) + (range->w >> 1);
  }
  attr = Collision_GetAttrAtTilesOnly(x, z->pos.y);
  if ((attr & 0xF) < 2) {
    dy = Collision_PushOutUpTilesOnly(x, z->pos.y);
    if (dy < 0) {
      z->pos.y += dy;
      ZERO_B4(z)->quicksandTimer = 0x10;
    }
  }
  return 0;
}

/**
 * @brief プレイヤーの近くにある Collider を z->colliders に集める
 * @details Collider の大きさに 31 ピクセルずつ足した範囲に, 体の中心 (座標の 15 ピクセル上) が入っているものを集める
 * @param z プレイヤー
 */
// 残差は 81/86 命令, ループの外に出す値の違い (原典は collider の数と座標の 15 ピクセル上を出し, z->colliders と gWorld.map.colliders の番地はループの中で作る)
// Tier A は試済 (体の中心をループの前に求める形, PIXEL(31) を先に書く形はどちらも 93 命令に増えて悪化), 未: Tier C
// ZERO_B4(z)-> で書く形も試済 (原典どおり center を gWorld.map.colliders[i] の直接で先に読み y - PIXEL(15) をループの前に出す形は 93 命令, hw / hh を COLLIDER(i)-> で読むと 88 命令 15 か所, どれも塊は 7 より多い)
NON_MATCH void Player_CollectNearbyColliders(Player* z) {
#ifdef NONMATCHING_C
  u8 i;
  s32 x = z->pos.x;
  s32 y = z->pos.y;
  ZERO_B4D(z).colliderCount = 0;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    // Collider の大きさに 31 ピクセルずつ足した範囲に, 体の中心 (座標の 15 ピクセル上) が入っていれば近い
    Collider* c = &COLLIDER(i);
    const u32 hw = c->hw + PIXEL(31);
    const u32 hh = c->hh + PIXEL(31);
    if ((u32)(x - c->center.x) + hw < hw * 2) {
      if ((u32)(y - PIXEL(15) - c->center.y) + hh < hh * 2) {
        ZERO_B4D(z).colliders[ZERO_B4D(z).colliderCount] = i;
        ZERO_B4D(z).colliderCount++;
      }
    }
  }
#else
  INCFUNC("asm/func/Player_CollectNearbyColliders.inc");
#endif
}

/**
 * @brief 前のフレームで触れた Collider が動いた分だけ, プレイヤーも一緒に動かす (動く足場)
 * @details z->colliderIDs を見て, 動いた量が 16 ピクセル未満なら一緒に動かし, そのあと z->colliderIDs を空にする
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @return 0: そのまま, 1: Collider と地形に挟まれて押しつぶされる, 2: Collider に天井のトゲへ押しつけられる
 */
// 残差は 946/982 命令, 呼び出しと分岐の並びは原典と同じ, 原典は range を r8 に置き colliderIDs の番地をループの外でスタックに取る, 横に動かす区切りで命令が 21 少ない
// Tier A は試済 (地上, 壁ずり, 空中の順に並べ替えて呼び出し順が一致, ids をポインタに取るのと宣言順の入れ替えは悪化), colliderIDs を ZERO_B4(z)-> で触ると原典どおり番地がスタックに取られるが, スタックとレジスタの割り当てがずれて塊は 107 から 155 に増える, 未: Tier C
NON_MATCH u8 Player_MoveWithColliders(Player* z, const Rect* range) {
#ifdef NONMATCHING_C
  const s32 x0 = z->pos.x;
  const s32 y0 = z->pos.y;
  s32 dy = 0;
  u8 result = 0;
  u8 i;

  ZERO_B4(z)->pushedOut = FALSE;

  // 前のフレームで触れた Collider ごとに
  for (i = 0; (i < ARRAY_COUNT(ZERO_B4D(z).colliderIDs)) && (ZERO_B4D(z).colliderIDs[i] != 0xFFFF); i++) {
    u8 n;
    bool32 notFound = TRUE;
    for (n = 0; n < gWorld.map.colliderLen; n++) {
      if (COLLIDER(n).id == ZERO_B4D(z).colliderIDs[i]) {
        notFound = FALSE;
        break;
      }
    }
    ZERO_B4D(z).colliderIDs[i] = 0xFFFF;
    if (notFound) {
      continue;
    }

    // 横に動いた分だけ一緒に動かす
    {
      const s32 dx = COLLIDER(n).center.x - COLLIDER(n).prevCenter.x;
      if ((dx != 0) && (abs(dx) < PIXEL(16))) {
        s32 x;
        z->pos.x += dx;
        // 動いた向きの面
        if (dx > 0) {
          if (z->flags & X_FLIP) {
            x = z->pos.x - range->x + (range->w >> 1);
          } else {
            x = z->pos.x + range->x + (range->w >> 1);
          }
        } else {
          if (z->flags & X_FLIP) {
            x = z->pos.x - range->x - (range->w >> 1);
          } else {
            x = z->pos.x + range->x - (range->w >> 1);
          }
        }

        // 壁ずり中に, 壁と Collider に挟まれたら押しつぶされる
        if (z->mode[1] == ZERO_WALL) {
          s32 y;
          const s32 opposite = x + ((x < z->pos.x) ? range->w : -range->w);
          y = z->pos.y + range->y + (range->h >> 1);
          if (Collision_GetAttrAtTilesOnly(x, y) || Player_GetColliderAttrAt(z, x, y)) {
            if (Collision_GetAttrAtTilesOnly(opposite, y)) {
              return 1;
            }
            if (Player_GetColliderAttrAt(z, opposite, y)) {
              return 1;
            }
          }
          y = z->pos.y + range->y - (range->h >> 1);
          if (Collision_GetAttrAtTilesOnly(x, y) || Player_GetColliderAttrAt(z, x, y)) {
            if (Collision_GetAttrAtTilesOnly(opposite, y)) {
              return 1;
            }
            if (Player_GetColliderAttrAt(z, opposite, y)) {
              return 1;
            }
          }
        }

        // 動いた先の地形の壁から, 足元, 中央, 頭で押し出す
        if (dx > 0) {
          s32 d = Collision_PushOutLeftTilesOnly(x, z->pos.y + range->y + (range->h >> 1));
          if (d < 0) {
            z->pos.x += d;
          }
          d = Collision_PushOutLeftTilesOnly(x, z->pos.y + range->y);
          if (d < 0) {
            z->pos.x += d;
          }
          d = Collision_PushOutLeftTilesOnly(x, z->pos.y + range->y - (range->h >> 1));
          if (d < 0) {
            z->pos.x += d;
          }
        } else {
          s32 d = Collision_PushOutRightTilesOnly(x, z->pos.y + range->y + (range->h >> 1));
          if (d > 0) {
            z->pos.x += d;
          }
          d = Collision_PushOutRightTilesOnly(x, z->pos.y + range->y);
          if (d > 0) {
            z->pos.x += d;
          }
          d = Collision_PushOutRightTilesOnly(x, z->pos.y + range->y - (range->h >> 1));
          if (d > 0) {
            z->pos.x += d;
          }
        }
      }
    }

    // 縦は, 上に乗っている (か壁ずり中の) Collider のうち, 一番上へ動いたものに合わせる
    {
      const s32 center_y = COLLIDER(n).center.y;
      const s32 d = center_y - COLLIDER(n).prevCenter.y;
      if ((d != 0) && ((z->mode[1] == ZERO_WALL) || (z->pos.y <= center_y)) && ((dy == 0) || (d < dy))) {
        dy = d;
      }
    }
  }

  if ((dy != 0) && (abs(dy) < PIXEL(16))) {
    const s32 y = z->pos.y + dy;
    z->pos.y = y;
    if (ZERO_B4(z)->onGround) {
      // 地上
      if (dy > 0) {
        // 下へ動いて床にめり込んだら, 一番めり込んだ分だけ上へ押し出す
        s32 x;
        if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y))) {
          dy = Collision_PushOutUpTilesOnly(z->pos.x, z->pos.y);
        }
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x + (range->w >> 1);
        } else {
          x = z->pos.x + range->x - (range->w >> 1);
        }
        if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(x, z->pos.y))) {
          s32 d = Collision_PushOutUpTilesOnly(x, z->pos.y);
          if (d < dy) {
            dy = d;
          }
        }
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x - (range->w >> 1);
        } else {
          x = z->pos.x + range->x + (range->w >> 1);
        }
        if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(x, z->pos.y))) {
          s32 d = Collision_PushOutUpTilesOnly(x, z->pos.y);
          if (d < dy) {
            dy = d;
          }
        }
        if (dy < 0) {
          // 元の位置で足元が埋まっていて, 頭の上で Collider が縦に動いていれば押しつぶされる
          if (Collision_PushOutUpTilesOnly(x0, y0 + 1) == -1) {
            if (z->flags & X_FLIP) {
              x = z->pos.x - range->x + (range->w >> 1);
            } else {
              x = z->pos.x + range->x - (range->w >> 1);
            }
            if (Player_IsInVerticallyMovingCollider(z, x, z->pos.y + range->y - (range->h >> 1))) {
              return 1;
            }
            if (z->flags & X_FLIP) {
              x = z->pos.x - range->x - (range->w >> 1);
            } else {
              x = z->pos.x + range->x + (range->w >> 1);
            }
            if (Player_IsInVerticallyMovingCollider(z, x, z->pos.y + range->y - (range->h >> 1))) {
              return 1;
            }
          }
          z->pos.y += dy;
        }
      } else if (dy < 0) {
        // 上へ動いて, 頭の両端が天井にめり込んだら押しつぶされる
        s32 x;
        const s32 head = y + range->y - (range->h >> 1);
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x + (range->w >> 1);
        } else {
          x = z->pos.x + range->x - (range->w >> 1);
        }
        if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(x, head)) && (Collision_PushOutDownTilesOnly(x, head) > 0)) {
          return 1;
        }
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x - (range->w >> 1);
        } else {
          x = z->pos.x + range->x + (range->w >> 1);
        }
        if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(x, head)) && (Collision_PushOutDownTilesOnly(x, head) > 0)) {
          return 1;
        }
      }
    } else if (z->mode[1] == ZERO_WALL) {
      // 壁ずり中
      if (dy > 0) {
        // 下へ動いて床や Collider にめり込んだら, 一番めり込んだ分だけ上へ押し出す
        s32 x, d;
        dy = Collision_PushOutUpTilesOnly(z->pos.x, y);
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x + (range->w >> 1);
        } else {
          x = z->pos.x + range->x - (range->w >> 1);
        }
        d = Collision_PushOutUpTilesOnly(x, z->pos.y);
        if (d < dy) {
          dy = d;
        }
        d = Player_CalcColliderPushOutY(z, x, z->pos.y);
        if (d < dy) {
          dy = d;
        }
        if (z->flags & X_FLIP) {
          x = z->pos.x - range->x - (range->w >> 1);
        } else {
          x = z->pos.x + range->x + (range->w >> 1);
        }
        d = Collision_PushOutUpTilesOnly(x, z->pos.y);
        if (d < dy) {
          dy = d;
        }
        d = Player_CalcColliderPushOutY(z, x, z->pos.y);
        if (d < dy) {
          dy = d;
        }
        if (dy < 0) {
          z->pos.y += dy;
        }
      } else if (dy < 0) {
        // 上へ動いて天井にめり込んだら下へ押し出す, 天井がトゲなら死ぬ
        const TileAttr attr = Collision_GetAttrAtTilesOnly(z->pos.x, y - PIXEL(30));
        if (attr != 0) {
          s32 d = Collision_PushOutDownTilesOnly(z->pos.x, z->pos.y - PIXEL(30));
          if (d > 0) {
            z->pos.y += 1 + d;
          }
          if (attr & TATTR_SPIKE) {
            result = 2;
          }
        }
      }
    } else {
      // 空中: 上へ動いて天井にめり込んだら下へ, 下へ動いて床にめり込んだら上へ押し出す
      if ((dy < 0) && !IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y - PIXEL(30)))) {
        s32 d = Collision_PushOutDownTilesOnly(z->pos.x, z->pos.y - PIXEL(30));
        if (d > 0) {
          z->pos.y += 1 + d;
        }
      }
      if ((dy > 0) && !IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y))) {
        dy = Collision_PushOutUpTilesOnly(z->pos.x, z->pos.y);
        if (dy < 0) {
          z->pos.y = z->pos.y - 1 + dy;
        }
      }
    }
  }

  if ((x0 != z->pos.x) || (y0 != z->pos.y)) {
    ZERO_B4(z)->pushedOut = TRUE;
  }
  return result;
#else
  INCFUNC("asm/func/Player_MoveWithColliders.inc");
#endif
}

/**
 * @brief (x, y) が Collider にめり込んでいたら, 横か縦のどちらかに押し出す
 * @details 動いていない Collider は横に押し出し, 押し出す量が 16 ピクセル以上なら縦に押し出す,
 *          動いている Collider は押し出す量の大小と押し出した先の地形を見て向きを決める
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @param delta 押し出した量を返す先
 * @return 押し出した Collider の attr, 押し出さなければ 0
 */
// 残差は 513/516 命令 (塊 51), 動く Collider の分岐で onGround のときの delta->y = 0 が別の 0 の代入とまとめられる (原典は r4 に 0 を作ってその場で入れる) のと, それに伴うレジスタの入れ替わり
// 効いたもの: 動いていない Collider で横に押し出したときを continue でなく else で末尾の pushedOut = TRUE に合流させる (塊 73 から 51)
// Tier A は試済 (左側の判定を || の向きに, 右側も同じに, z->pos.y - PIXEL(10) <= y と z->pos.y - PIXEL(30) + delta->y は 504 命令に減って悪化), 未: Tier C
NON_MATCH static TileAttr Player_PushOutOfColliderXY(Player* z, s32 x, s32 y, Coords32* delta) {
#ifdef NONMATCHING_C
  TileAttr attr = 0;
  u8 i;
  delta->x = delta->y = 0;

  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).center.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        if ((COLLIDER(n).center.x == COLLIDER(n).prevCenter.x) && (COLLIDER(n).center.y == COLLIDER(n).prevCenter.y)) {
          // 動いていない Collider: まず横に押し出し, 押し出す量が 16 ピクセル以上なら縦に押し出す
          s32 center_x = COLLIDER(n).center.x;
          if (center_x < z->pos.x) {
            delta->x = (center_x + COLLIDER(n).hw) - x;
          } else {
            delta->x = (center_x - COLLIDER(n).hw) - x - 1;
          }
          if ((delta->x != 0) && (abs(delta->x) < PIXEL(16))) {
            attr = COLLIDER(n).attr;
            z->pos.x += delta->x;
            x += delta->x;
          } else {
            delta->x = 0;
            if (y > z->pos.y - PIXEL(16)) {
              delta->y = (COLLIDER(n).center.y - COLLIDER(n).hh) - y - 1;
            } else {
              delta->y = (COLLIDER(n).center.y + COLLIDER(n).hh) - y;
            }
            if (delta->y == 0) {
              continue;
            }
            attr = COLLIDER(n).attr;
            z->pos.y += delta->y;
            y += delta->y;
          }
        } else {
          // 動いている Collider: 横と縦の押し出す量を比べ, 少なくて済み, 押し出した先が地形や Collider で塞がっていない向きに押し出す
          s32 center_x = COLLIDER(n).center.x;
          if (center_x < z->pos.x) {
            // Collider が左にあるので右へ押し出す
            s32 center_y;
            delta->x = (center_x + COLLIDER(n).hw) - x;
            center_y = COLLIDER(n).center.y;
            if (center_y < y) {
              // Collider が上にある, 地上でなく, 縦の方が少なくて済み, 下へ押し出した先が空いていれば下へ
              if (ZERO_B4(z)->onGround) {
                delta->y = 0;
              } else {
                delta->y = (center_y + COLLIDER(n).hh) - y;
                if ((delta->x < delta->y) || (z->pos.y == y) || Collision_GetAttrAtTilesOnly(x, z->pos.y + delta->y) || Player_GetColliderAttrAt(z, x, z->pos.y + delta->y)) {
                  delta->y = 0;
                } else {
                  delta->x = 0;
                }
              }
            } else {
              // Collider が下にある, 横の方が少なくて済めば, 横へ押し出した先が空いていれば横へ
              delta->y = (center_y - COLLIDER(n).hh) - y - 1;
              if (delta->x < -delta->y) {
                if (Collision_GetAttrAtTilesOnly(z->pos.x + delta->x, z->pos.y) || Player_GetColliderAttrAt(z, z->pos.x + delta->x, z->pos.y)) {
                  delta->x = 0;
                } else {
                  delta->y = 0;
                }
              } else {
                // そうでなければ, 上へ押し出した先で頭 (30 ピクセル上) が空いていれば上へ
                if ((y >= z->pos.y - PIXEL(10)) && (Collision_GetAttrAtTilesOnly(x, z->pos.y + delta->y - PIXEL(30)) == 0) && (Player_GetColliderAttrAt(z, x, z->pos.y + delta->y - PIXEL(30)) == 0)) {
                  delta->x = 0;
                } else {
                  delta->y = 0;
                }
              }
            }
          } else {
            // Collider が右にあるので左へ押し出す
            s32 center_y;
            delta->x = (center_x - COLLIDER(n).hw) - x - 1;
            center_y = COLLIDER(n).center.y;
            if (center_y < y) {
              // Collider が上にある, 地上でなく, 縦の方が少なくて済み, 下へ押し出した先が空いていれば下へ
              if (ZERO_B4(z)->onGround) {
                delta->y = 0;
              } else {
                delta->y = (center_y + COLLIDER(n).hh) - y;
                if ((-delta->x < delta->y) || (z->pos.y == y) || Collision_GetAttrAtTilesOnly(x, z->pos.y + delta->y) || Player_GetColliderAttrAt(z, x, z->pos.y + delta->y)) {
                  delta->y = 0;
                } else {
                  delta->x = 0;
                }
              }
            } else {
              // Collider が下にある, 横の方が少なくて済めば, 横へ押し出した先が空いていれば横へ
              delta->y = (center_y - COLLIDER(n).hh) - y - 1;
              if (-delta->x < -delta->y) {
                if (Collision_GetAttrAtTilesOnly(z->pos.x + delta->x, z->pos.y) || Player_GetColliderAttrAt(z, z->pos.x + delta->x, z->pos.y)) {
                  delta->x = 0;
                } else {
                  delta->y = 0;
                }
              } else {
                // そうでなければ, 上へ押し出した先で頭 (30 ピクセル上) が空いていれば上へ
                if ((y >= z->pos.y - PIXEL(10)) && (Collision_GetAttrAtTilesOnly(x, z->pos.y + delta->y - PIXEL(30)) == 0) && (Player_GetColliderAttrAt(z, x, z->pos.y + delta->y - PIXEL(30)) == 0)) {
                  delta->x = 0;
                } else {
                  delta->y = 0;
                }
              }
            }
          }

          if (delta->x != 0) {
            z->pos.x += delta->x;
            x += delta->x;
          } else if (delta->y != 0) {
            z->pos.y += delta->y;
            y += delta->y;
          } else {
            continue;
          }
          attr = COLLIDER(n).attr;
        }
        ZERO_B4(z)->pushedOut = TRUE;
      }
    }
  }
  return attr;
#else
  INCFUNC("asm/func/Player_PushOutOfColliderXY.inc");
#endif
}

/**
 * @brief (x, y) が Collider にめり込んでいたら, プレイヤーを横に押し出す
 * @details プレイヤーの中心がある側へ押し出し, z->pushedOut を TRUE にする
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @param delta 押し出した量を返す先
 * @return 押し出した Collider の attr, 押し出さなければ 0
 */
static TileAttr Player_PushOutOfColliderX(Player* z, s32 x, s32 y, Coords32* delta) {
  u8 i;
  TileAttr attr = 0;
  delta->x = delta->y = 0;

  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).center.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        s32 center_x;
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        center_x = COLLIDER(n).center.x;
        if (center_x < z->pos.x) {
          delta->x = (center_x + COLLIDER(n).hw) - x;
        } else {
          delta->x = (center_x - COLLIDER(n).hw) - x - 1;
        }
        if (delta->x != 0) {
          attr = COLLIDER(n).attr;
          z->pos.x += delta->x;
          x += delta->x;
          ZERO_B4(z)->pushedOut = TRUE;
        }
      }
    }
  }
  return attr;
}

/**
 * @brief (x, y) が Collider にめり込んでいたら, プレイヤーを縦に押し出す
 * @details z->pushedOut を TRUE にする
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @param delta 押し出した量を返す先
 * @return 押し出した Collider の attr, 押し出さなければ 0
 * @note 0x08027F0C
 */
TileAttr Player_PushOutOfColliderY(Player* z, s32 x, s32 y, Coords32* delta) {
  u8 i;
  TileAttr attr = 0;
  delta->x = delta->y = 0;

  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).center.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        s32 center;
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        center = COLLIDER(n).center.y;
        if (center < y) {
          if (y == z->pos.y) {
            delta->y = (center - COLLIDER(n).hh) - y - 1;
          } else {
            delta->y = (center + COLLIDER(n).hh) - y;
          }
        } else {
          delta->y = (center - COLLIDER(n).hh) - y - 1;
        }

        if (delta->y != 0) {
          attr = COLLIDER(n).attr;
          z->pos.y += delta->y;
          y += delta->y;
          ZERO_B4(z)->pushedOut = TRUE;
        }
      }
    }
  }
  return attr;
}

/**
 * @brief (x, y) を Collider から横に押し出す量を計算する (プレイヤーは動かさない)
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出す量 (複数あれば絶対値が最も小さいもの), なければ 0
 */
static s32 Player_CalcColliderPushOutX(Player* z, s32 x, s32 y) {
  s32 result = 0;
  u8 i;
  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).center.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        s32 center_x, d;
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        center_x = COLLIDER(n).center.x;
        if (center_x < z->pos.x) {
          d = (center_x + COLLIDER(n).hw) - x;
        } else {
          d = (center_x - COLLIDER(n).hw) - x - 1;
        }
        if (result == 0) {
          result = d;
        } else if (abs(d) < abs(result)) {
          result = d;
        }
      }
    }
  }
  return result;
}

/**
 * @brief (x, y) を Collider から縦に押し出す量を計算する (プレイヤーは動かさない)
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出す量 (複数あれば最も大きいもの), なければ 0
 */
static s32 Player_CalcColliderPushOutY(Player* z, s32 x, s32 y) {
  s32 result = 0;
  u8 i;
  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).center.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        s32 center, d;
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        center = COLLIDER(n).center.y;
        if (center < y) {
          d = (center + COLLIDER(n).hh) - y;
        } else {
          d = (center - COLLIDER(n).hh) - y - 1;
        }
        if (result == 0) {
          result = d;
        } else if (d > result) {
          result = d;
        }
      }
    }
  }
  return result;
}

/**
 * @brief (x, y) を含む Collider を探し, 触れたことを記録して attr を返す
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 見つかった Collider の attr, なければ 0
 * @note 0x080281E8
 */
static TileAttr Player_TouchColliderAt(Player* z, s32 x, s32 y) {
  u8 i;
  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 ofs_x = (u32)(x - COLLIDER(n).center.x);
    const u32 hw = COLLIDER(n).hw;
    if (ofs_x + hw < hw * 2) {  // (x > (center_x - hw)) && (x < (center_x + hw))
      const u32 ofs_y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (ofs_y + hh < hh * 2) {
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        return COLLIDER(n).attr;
      }
    }
  }
  return 0;
}

/**
 * @brief Player_TouchColliderAt を, Collider の前のフレームの位置 (unk_10) で行う
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 見つかった Collider の attr, なければ 0
 */
static TileAttr Player_TouchPrevColliderAt(Player* z, s32 x, s32 y) {
  u8 i;
  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    u8 n = ZERO_B4(z)->colliders[i];
    const u32 _x = (u32)(x - COLLIDER(n).prevCenter.x);
    const u32 w = COLLIDER(n).hw;
    if (_x + w < w * 2) {
      const u32 _y = (y - COLLIDER(n).prevCenter.y);
      const u32 hh = COLLIDER(n).hh;
      if (_y + hh < hh * 2) {
        Player_RecordTouchedCollider(z, COLLIDER(n).id);
        return COLLIDER(n).attr;
      }
    }
  }
  return 0;
}

/**
 * @brief (x, y) を含む Collider のうち, 前のフレームから縦にだけ動いたものがあるか
 * @param p プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return あれば TRUE
 * @note 0x08028338
 */
static bool16 Player_IsInVerticallyMovingCollider(Player* p, s32 x, s32 y) {
  u8 i;
  for (i = 0; i < ZERO_B4(p)->colliderCount; i++) {
    const u8 n = ZERO_B4(p)->colliders[i];
    const s32 cx = COLLIDER(n).center.x;
    const u32 ofs_x = (u32)(x - cx);
    const u32 hw = COLLIDER(n).hw;
    if (ofs_x + hw < hw * 2) {  // (x > (cx - hw)) && (x < (cx + hw))
      const s32 cy = COLLIDER(n).center.y;
      const u32 ofs_y = (u32)(y - cy);
      const u32 hh = COLLIDER(n).hh;
      if (ofs_y + hh < hh * 2) {
        // 前のフレームから横には動かず, 縦にだけ動いた
        if (cx == COLLIDER(n).prevCenter.x) {
          if (cy != COLLIDER(n).prevCenter.y) {
            return TRUE;
          }
        }
      }
    }
  }
  return FALSE;
}

/**
 * @brief (x, y) を含む Collider の attr を返す (触れたことは記録しない)
 * @param p プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 見つかった Collider の attr, なければ 0
 * @note 0x080283EC
 */
static TileAttr Player_GetColliderAttrAt(Player* p, s32 x, s32 y) {
  u8 i;
  for (i = 0; i < ZERO_B4(p)->colliderCount; i++) {
    u8 n = ZERO_B4(p)->colliders[i];
    const u32 ofs_x = (u32)(x - COLLIDER(n).center.x);
    const u32 hw = COLLIDER(n).hw;
    if (ofs_x + hw < hw * 2) {  // (x > (center_x - hw)) && (x < (center_x + hw))
      const u32 ofs_y = (y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (ofs_y + hh < hh * 2) {
        return COLLIDER(n).attr;
      }
    }
  }
  return 0;
}

/**
 * @brief (x, y) が固体の Collider の中にあり, 向いている側の面に接しているか
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 接していれば TRUE
 */
// 残差は 93/93 命令 (塊 5) でレジスタの割り当てだけ, 原典は collider の数を条件のまま読んでからループの外に出して sb に置く (こちらは count に受けて r8), 面の位置の比較の値と定数のレジスタが逆
// Tier A は試済 (面の位置を符号付きで比べる形), ZERO_B4(z)-> にして数を i < ZERO_B4(z)->colliderCount のまま書くと 0x880F などの定数を外に出して 98〜99 命令, attr を TileAttr に受けると ldrh の入れ替わりが消える, 未: Tier C
NON_MATCH static bool8 Player_IsAgainstCollider(Player* z, s32 x, s32 y) {
#ifdef NONMATCHING_C
  u8 i, count;
  for (i = 0, count = ZERO_B4(z)->colliderCount; i < count; i++) {
    const u8 n = ZERO_B4(z)->colliders[i];
    const s32 center_x = COLLIDER(n).center.x;
    const u32 ofs_x = (u32)(x - center_x);
    const u32 hw = COLLIDER(n).hw;
    if (ofs_x + hw < hw * 2) {
      const u32 ofs_y = (u32)(y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (ofs_y + hh < hh * 2) {
        // 固体の Collider で, 向いている側の面が x から 1 ピクセル以内にあれば接している
        const TileAttr attr = COLLIDER(n).attr;
        if ((attr & 0x880F) == 1) {
          if (z->flags & X_FLIP) {
            if (center_x - (s32)(hw >> 1) - x > -PIXEL(1)) {
              return TRUE;
            }
          } else {
            if (center_x + (s32)(hw >> 1) - x < PIXEL(1)) {
              return TRUE;
            }
          }
        }
      }
    }
  }
  return FALSE;
#else
  INCFUNC("asm/func/Player_IsAgainstCollider.inc");
#endif
}

/**
 * @brief Player_CheckWallJump の Collider 版, (x, y) の近くに蹴れる Collider の面があるか
 * @param z プレイヤー
 * @param x Coord X
 * @param y Coord Y
 * @return 0: ない, 1 か 2: 壁蹴りの向き (Player_CheckWallJump と同じ)
 */
static u8 Player_CheckColliderWallJump(Player* z, s32 x, s32 y) {
  u8 i;
  for (i = 0; i < ZERO_B4(z)->colliderCount; i++) {
    const u8 n = ZERO_B4(z)->colliders[i];
    const s32 center_x = COLLIDER(n).center.x;
    const u32 ofs_x = (u32)(x - center_x);
    const u32 hw = COLLIDER(n).hw;
    if (ofs_x + hw < hw * 2) {
      const u32 ofs_y = (u32)(y - COLLIDER(n).center.y);
      const u32 hh = COLLIDER(n).hh;
      if (ofs_y + hh < hh * 2) {
        // 固体の Collider で, x が中心より右なら右の面から 4 ピクセル以内のとき 1, 中心より左なら 2 (向きは Player_CheckWallJump と同じ)
        const TileAttr attr = COLLIDER(n).attr;
        if ((attr & 0x880F) == 1) {
          const s32 d = (center_x + (hw >> 1)) - x;
          if (x > center_x) {
            if (d < PIXEL(4)) {
              return 1;
            }
          } else {
            if (d > -PIXEL(4)) {
              return 2;
            }
          }
        }
      }
    }
  }
  return 0;
}

/**
 * @brief 触れた Collider の ID を z->colliderIDs に記録する (記録済みなら何もしない)
 * @param z プレイヤー
 * @param id Collider の ID
 * @note 0x0802862C
 */
static void Player_RecordTouchedCollider(Player* z, u16 id) {
  s32 i;
  for (i = 0; i < ARRAY_COUNT(ZERO_B4(z)->colliderIDs); i++) {
    if (ZERO_B4(z)->colliderIDs[i] == 0xFFFF) {
      ZERO_B4(z)->colliderIDs[i] = id;
      return;
    }
    if (ZERO_B4(z)->colliderIDs[i] == id) {
      break;
    }
  }
}

/**
 * @brief 周りの地形の効果をかける (横風, トゲ, 押しつぶし, 砂地獄, 滑る床, ベルトコンベア)
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @return 0: そのまま, 1: トゲに当たって死ぬ, 2: 動く Collider に押しつぶされる
 */
// 残差は 637/646 命令 (塊 71), 命令の並びはほぼ同じで, 側面のトゲを数える spike が原典では r3 に置かれ呼び出しの前後でスタックに退避される (こちらは r7), onGround の番地を r8 に残すかどうか
// Tier A は試済 (数える変数を区切りごとに分けるのと側面の判定を static inline にするのは悪化), horizontalSlide を ZERO_B4(z)-> にすると塊 76 から 73, b4 をやめると 71, onGround を ZERO_B4(z)-> にすると 123 に悪化, 未: Tier C
NON_MATCH u8 Player_ApplyTerrainEffects(Player* z, const Rect* range) {
#ifdef NONMATCHING_C
  s32 x[3];
  s32 y[3];
  u8 i, spike, empty, antTrap, slip;
  TileAttr attr;

  ZERO_B4(z)->antlion = FALSE;
  ZERO_B4(z)->slip = FALSE;

  // 体の中央と, 左右の面の 1 ピクセル外側
  x[0] = z->pos.x;
  if (z->flags & X_FLIP) {
    x[1] = x[0] - range->x + (range->w >> 1) + 1;
    x[2] = x[0] - range->x - (range->w >> 1) - 1;
  } else {
    x[1] = x[0] + range->x + (range->w >> 1) + 1;
    x[2] = x[0] + range->x - (range->w >> 1) - 1;
  }
  // 足元, 中央, 頭
  y[0] = z->pos.y + range->y + (range->h >> 1);
  y[1] = z->pos.y + range->y;
  y[2] = z->pos.y + range->y - (range->h >> 1);

  // 風などで横に押されていれば, その分だけ動かして地形の壁から押し出す
  if (ZERO_B4(z)->horizontalSlide != 0) {
    s32 dx;
    z->pos.x += ZERO_B4(z)->horizontalSlide;
    if (ZERO_B4(z)->horizontalSlide > 0) {
      dx = Collision_PushOutLeftTilesOnly(x[1], z->pos.y);
      if (dx < 0) {
        z->pos.x += dx;
      }
    } else {
      dx = Collision_PushOutRightTilesOnly(x[2], z->pos.y);
      if (dx > 0) {
        z->pos.x += dx;
      }
    }
    ZERO_B4(z)->horizontalSlide = 0;
  }

  // 右へ進もうとしていて, 右の面がトゲに接していれば死ぬ
  if ((ZERO_B4(z)->deltaX > 0) || (ZERO_B4(z)->input.pad & PAD_RIGHT) || (!(z->flags & X_FLIP) && ZERO_B4(z)->bodyShape)) {
    empty = 0;
    spike = 0;
    for (i = 0; i < 3; i++) {
      if ((Player_GetColliderAttrAt(z, x[1], y[i]) & 0xF) == SHAPE_BLOCK) {
        break;
      }
      attr = Collision_GetAttrAtTilesOnly(x[1], y[i]);
      if (attr & TATTR_SPIKE) {
        spike++;
      } else if ((attr & 0xF) == SHAPE_EMPTY) {
        empty++;
      } else if ((attr & 0xF) == SHAPE_BLOCK) {
        break;
      }
    }
    if ((spike != 0) && (spike + empty == 3)) {
      if (((z->body).invincibleTime == 0) || ZERO_B4(z)->damagedThisFrame) {
        return 1;
      }
    }
  }

  // 左へ進もうとしていて, 左の面がトゲに接していれば死ぬ
  if ((ZERO_B4(z)->deltaX < 0) || (ZERO_B4(z)->input.pad & PAD_LEFT) || (!(z->flags & X_FLIP) && ZERO_B4(z)->bodyShape)) {
    empty = 0;
    spike = 0;
    for (i = 0; i < 3; i++) {
      if ((Player_GetColliderAttrAt(z, x[2], y[i]) & 0xF) == SHAPE_BLOCK) {
        break;
      }
      attr = Collision_GetAttrAtTilesOnly(x[2], y[i]);
      if (attr & TATTR_SPIKE) {
        spike++;
      } else if ((attr & 0xF) == SHAPE_EMPTY) {
        empty++;
      } else if ((attr & 0xF) == SHAPE_BLOCK) {
        break;
      }
    }
    if ((spike != 0) && (spike + empty == 3)) {
      if (((z->body).invincibleTime == 0) || ZERO_B4(z)->damagedThisFrame) {
        return 1;
      }
    }
  }

  // ここからは足元の 1 ピクセル下と頭の 1 ピクセル上を, 体の中央と両端で見る
  y[0] = z->pos.y + range->y + (range->h >> 1) + 1;
  y[2] = z->pos.y + range->y - (range->h >> 1) - 1;
  if (z->flags & X_FLIP) {
    x[1] = z->pos.x - range->x + (range->w >> 1);
    x[2] = z->pos.x - range->x - (range->w >> 1);
  } else {
    x[1] = z->pos.x + range->x - (range->w >> 1);
    x[2] = z->pos.x + range->x + (range->w >> 1);
  }

  // 頭がトゲに接していれば死ぬ
  empty = 0;
  spike = 0;
  for (i = 0; i < 3; i++) {
    attr = Collision_GetAttrAtTilesOnly(x[i], y[2]);
    if (attr & TATTR_SPIKE) {
      spike++;
    }
    if ((attr & 0xF) == SHAPE_EMPTY) {
      empty++;
    }
  }
  if ((spike != 0) && (spike + empty == 3)) {
    if (((z->body).invincibleTime == 0) || ZERO_B4(z)->damagedThisFrame) {
      return 1;
    }
  }

  // 地上で, 足元が地形に埋まり, 頭の上で Collider が縦に動いていれば, 押しつぶされる
  if (ZERO_B4D(z).onGround && ((Collision_PushOutUpTilesOnly(x[1], y[0]) == -1) || (Collision_PushOutUpTilesOnly(x[2], y[0]) == -1)) && (Player_IsInVerticallyMovingCollider(z, x[1], y[2] + 1) || Player_IsInVerticallyMovingCollider(z, x[2], y[2] + 1))) {
    return 2;
  }

  // 足元
  antTrap = 0;
  spike = 0;
  empty = 0;
  slip = 0;
  for (i = 0; i < 3; i++) {
    attr = Collision_GetAttrAtTilesOnly(x[i], y[0]);
    if (attr & TATTR_ANTTRAP) {
      antTrap++;
    }
    if (attr & TATTR_SPIKE) {
      spike++;
    }
    if ((attr & 0xF) == SHAPE_EMPTY) {
      empty++;
    }
    if (attr & TATTR_SLIP) {
      slip++;
    }
  }

  // トゲの上に立っていれば死ぬ
  if ((spike != 0) && (spike + empty == 3)) {
    if (((z->body).invincibleTime == 0) || ZERO_B4(z)->damagedThisFrame) {
      return 1;
    }
  }

  // 砂地獄の上に立っていれば沈む, ライトボディなら沈まない (足元が砂地獄に埋まっているときは沈んでいる扱い)
  if ((antTrap != 0) && (antTrap + empty == 3)) {
    if ((ZERO_B4(z)->status).body == BODY_CHIP_LIGHT) {
      if (Collision_GetAttrAtTilesOnly(x[0], y[0] - 1) & TATTR_ANTTRAP) {
        ZERO_B4(z)->antlion = TRUE;
      }
    } else {
      z->pos.y += PIXEL(0.125);
      ZERO_B4(z)->antlion = TRUE;
    }
  }

  // 滑る床, スパイクとアルティメットのフットチップなら滑らない
  if (((ZERO_B4(z)->status).foot != FOOT_CHIP_SPIKE) && ((ZERO_B4(z)->status).foot != FOOT_CHIP_ULTIMA)) {
    if (((slip != 0) && (slip + empty == 3)) || ZERO_B4(z)->globbed) {
      ZERO_B4(z)->slip = TRUE;
    }
    if (Player_GetColliderAttrAt(z, x[1], y[0]) & TATTR_SLIP) {
      ZERO_B4(z)->slip = TRUE;
    }
    if (Player_GetColliderAttrAt(z, x[2], y[0]) & TATTR_SLIP) {
      ZERO_B4(z)->slip = TRUE;
    }
  }

  // ベルトコンベアに乗っていれば流される
  if (ZERO_B4D(z).onGround) {
    for (i = 0; i < 3; i++) {
      attr = GetTileAttr(x[i], y[0]);
      if (attr & (TATTR_CONVEYOR0 | TATTR_CONVEYOR1)) {
        z->pos.x += Collision_GetConveyorSpeedAtTilesOnly((x[i] & 0xFFFFF000) + PIXEL(8), (y[0] & 0xFFFFF000) + 0xFFF);
        if (i == 0) {
          if (Collision_PushOutUpTilesOnly(z->pos.x, z->pos.y) < 0) {
            z->pos.y += Collision_PushOutUpTilesOnly(z->pos.x, z->pos.y);
          }
        }
        return 0;
      }
    }
  }
  return 0;
#else
  INCFUNC("asm/func/Player_ApplyTerrainEffects.inc");
#endif
}

/**
 * @brief 当たり判定の範囲の 4 隅のどれかが, 地形のブロック (すり抜け床と砂地獄を除く) か Collider の中にあるか調べる (未使用)
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @return どれかの隅が中にあれば TRUE
 */
static bool8 UNUSED Player_IsCornerInSolid(Player* z, const Rect* range) {
  bool8 hit[4] = {0};
  s32 x, y;
  TileAttr attr;
  u32 shape;

  if (z->flags & X_FLIP) {
    x = z->pos.x - range->x + (range->w >> 1);
  } else {
    x = z->pos.x + range->x - (range->w >> 1);
  }
  y = z->pos.y + range->y + (range->h >> 1);
  attr = Collision_GetAttrAtTilesOnly(x, y);
  shape = attr & 0xF;
  if ((shape == SHAPE_BLOCK) && !IS_SOFT_PLATFORM(attr) && !(attr & TATTR_ANTTRAP)) {
    hit[0] = TRUE;
  } else if (Player_GetColliderAttrAt(z, x, y) != 0) {
    hit[0] = TRUE;
  }
  y = z->pos.y + range->y - (range->h >> 1);
  attr = Collision_GetAttrAtTilesOnly(x, y);
  shape = attr & 0xF;
  if ((shape == SHAPE_BLOCK) && !IS_SOFT_PLATFORM(attr) && !(attr & TATTR_ANTTRAP)) {
    hit[1] = TRUE;
  } else if (Player_GetColliderAttrAt(z, x, y) != 0) {
    hit[1] = TRUE;
  }

  if (z->flags & X_FLIP) {
    x = z->pos.x - range->x - (range->w >> 1);
  } else {
    x = z->pos.x + range->x + (range->w >> 1);
  }
  y = z->pos.y + range->y + (range->h >> 1);
  attr = Collision_GetAttrAtTilesOnly(x, y);
  shape = attr & 0xF;
  if ((shape == SHAPE_BLOCK) && !IS_SOFT_PLATFORM(attr) && !(attr & TATTR_ANTTRAP)) {
    hit[2] = TRUE;
  } else if (Player_GetColliderAttrAt(z, x, y) != 0) {
    hit[2] = TRUE;
  }
  y = z->pos.y + range->y - (range->h >> 1);
  attr = Collision_GetAttrAtTilesOnly(x, y);
  shape = attr & 0xF;
  if ((shape == SHAPE_BLOCK) && !IS_SOFT_PLATFORM(attr) && !(attr & TATTR_ANTTRAP)) {
    hit[3] = TRUE;
  } else if (Player_GetColliderAttrAt(z, x, y) != 0) {
    hit[3] = TRUE;
  }

  if (hit[0] || hit[1] || hit[2] || hit[3]) {
    return TRUE;
  }
  return FALSE;
}

/**
 * @brief 地上でダッシュの姿勢になれるか (ダッシュの当たり判定が地形と Collider のすき間に収まるか)
 * @details 前後の端を壁から押し出すと反対側の端が固体にめり込むなら FALSE
 * @param z プレイヤー
 * @param range 当たり判定の範囲 (x, y は座標からのずれ, w, h は大きさ)
 * @return 収まるなら TRUE
 * @note 0x08028DB4
 */
// 残差はレジスタの割り当てだけ, 原典は range を r8, x1/x2 を r4/r5 に置き, そのため X_FLIP の分岐の ldrh がまとめられない (Player_ClampToBounds, Player_CheckWallJump と同じく引数が局所変数より後回し)
// Tier A は試済 (地形の押し出し量が 0 以上なら Collider の押し出し量に置き換える形で命令列が一致), 未: Tier C
NON_MATCH bool8 Player_CanGroundDash(Player* z, const Rect* range) {
#ifdef NONMATCHING_C
  s32 x1, x2;
  if (z->flags & X_FLIP) {
    x1 = z->pos.x - range->x + (range->w >> 1);
    x2 = z->pos.x - range->x - (range->w >> 1);
  } else {
    x1 = z->pos.x + range->x + (range->w >> 1);
    x2 = z->pos.x + range->x - (range->w >> 1);
  }

  {
    s32 y;
    if ((Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y + 1) & 0xF) == SHAPE_BLOCK) {
      y = (z->pos.y + range->y) + (range->h >> 1);
    } else {
      y = (z->pos.y + range->y);
    }
    {
      s32 dx = Collision_PushOutLeftTilesOnly(x1, y);
      if (!(dx < 0)) {
        dx = Player_CalcColliderPushOutX(z, x1, y);
      }
      if (dx < 0) {
        TileAttr attr = Collision_GetAttrAtTilesOnly(dx + x2, y);
        if (!(attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) {
          if (((attr & 0x0F) == SHAPE_BLOCK) || Player_GetColliderAttrAt(z, dx + x2, y)) {
            return FALSE;
          }
        }
      }
    }
    {
      s32 dx = Collision_PushOutRightTilesOnly(x2, y);
      if (!(dx > 0)) {
        dx = Player_CalcColliderPushOutX(z, x2, y);
      }
      if (dx > 0) {
        TileAttr attr = Collision_GetAttrAtTilesOnly(dx + x1, y);
        if (!(attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) {
          if (((attr & 0x0F) == SHAPE_BLOCK) || Player_GetColliderAttrAt(z, dx + x1, y)) {
            return FALSE;
          }
        }
      }
    }
  }

  {
    s32 y = (z->pos.y + range->y) - (range->h >> 1);
    {
      s32 dx = Collision_PushOutLeftTilesOnly(x1, y);
      if (!(dx < 0)) {
        dx = Player_CalcColliderPushOutX(z, x1, y);
      }
      if (dx < 0) {
        TileAttr attr = Collision_GetAttrAtTilesOnly(dx + x2, y);
        if (!(attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) {
          if (((attr & 0x0F) == SHAPE_BLOCK) || Player_GetColliderAttrAt(z, dx + x2, y)) {
            return FALSE;
          }
        }
      }
    }
    {
      s32 dx = Collision_PushOutRightTilesOnly(x2, y);
      if (!(dx > 0)) {
        dx = Player_CalcColliderPushOutX(z, x2, y);
      }
      if (dx > 0) {
        TileAttr attr = Collision_GetAttrAtTilesOnly(dx + x1, y);
        if (!(attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) {
          if (((attr & 0x0F) == SHAPE_BLOCK) || Player_GetColliderAttrAt(z, dx + x1, y)) {
            return FALSE;
          }
        }
      }
    }
  }
  return TRUE;

#else
  INCFUNC("asm/func/Player_CanGroundDash.inc");
#endif
}
