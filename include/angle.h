#ifndef __INCLUDE_ANGLE_H__
#define __INCLUDE_ANGLE_H__

#include "types.h"

// 角度は 1 周を 256 とする 0 〜 255 の整数, 0 が右, 64 が下 (画面の y は下が正なので値が増えると時計回り), SIN / COS にそのまま渡せる

/**
 * @brief ベクトル (x, y) の向きを角度で返す
 * @param x ベクトルの x 成分
 * @param y ベクトルの y 成分 (下が正)
 * @return 角度 (0 〜 255)
 * @note BIOS の ArcTan2 で求める, x, y の絶対値が 0x8000 以上なら収まるまで 16 で割ってから渡す
 */
s32 CalcAngle(s32 x, s32 y);

/**
 * @brief 点 (x1, y1) から点 (x2, y2) への向きを角度で返す
 * @param x1 始点の x 座標
 * @param y1 始点の y 座標
 * @param x2 終点の x 座標
 * @param y2 終点の y 座標
 * @return 角度 (0 〜 255)
 */
s32 CalcAngleBetweenPoints(s32 x1, s32 y1, s32 x2, s32 y2);

/**
 * @brief 座標 c1 から座標 c2 への向きを角度で返す
 * @param c1 始点の座標
 * @param c2 終点の座標
 * @return 角度 (0 〜 255)
 */
s32 CalcAngleBetweenCoords(Coords32* c1, Coords32* c2);

/**
 * @brief angle を target に向けて, 近い方の向きに最大 speed だけ回す
 * @param target 向けたい角度
 * @param angle 今の角度
 * @param speed 1 回に回せる最大の角度
 * @return 回したあとの角度 (0 〜 255), target との差が speed 以内なら target
 */
s32 ApproachAngle(s32 target, s32 angle, u32 speed);

#endif  // __INCLUDE_ANGLE_H__
