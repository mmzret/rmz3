#include "angle.h"

#include "global.h"

s32 CalcAngle(s32 x, s32 y) {
  u16 angle;
  s32 tmp;
  while (TRUE) {
    if (abs(x) < 0x8000) {
      if (abs(y) < 0x8000) {
        break;
      }
    }

    // Ceiling x
    tmp = x;
    if (tmp < 0) {
      tmp += 0xF;
    }
    x = (tmp >> 4);

    // Ceiling y
    tmp = y;
    if (tmp < 0) {
      tmp += 0xF;
    }
    y = (tmp >> 4);
  }

  angle = ArcTan2(x, y);
  return (((s32)(angle) + 0x80) >> 8) & 0xFF;
}

s32 CalcAngleBetweenPoints(s32 x1, s32 y1, s32 x2, s32 y2) { return CalcAngle(x2 - x1, y2 - y1); }

s32 CalcAngleBetweenCoords(Coords32* c1, Coords32* c2) { return CalcAngleBetweenPoints(c1->x, c1->y, c2->x, c2->y); }

// angle を target に向けて, 近い方の向きに最大 speed だけ回した角度を返す (speed 以内なら target になる)
s32 ApproachAngle(s32 target, s32 angle, u32 speed) {
  s32 diff = target - angle;
  if (((diff + speed) & 0xFF) <= speed * 2) {
    angle = target;
  } else {
    s32 dir;
    if ((diff & 0xFF) < 0x80) {
      dir = 1;
    } else {
      dir = -1;
    }
    angle = (angle + speed * dir) & 0xFF;
  }
  return angle;
}

// (x1, y1) から (x2, y2) への向きに, angle を最大 speed だけ回した角度を返す
static s32 ApproachAngleToPoint(s32 x1, s32 y1, s32 x2, s32 y2, s32 angle, u32 speed) { return ApproachAngle(CalcAngleBetweenPoints(x1, y1, x2, y2), angle, speed); }

// c1 から c2 への向きに, angle を最大 speed だけ回した角度を返す
static s32 UNUSED ApproachAngleToCoords(Coords32* c1, Coords32* c2, s32 angle, u32 speed) { return ApproachAngleToPoint(c1->x, c1->y, c2->x, c2->y, angle, speed); }

// 角度 a から角度 b への差を -128 〜 127 に収めて返す
static s32 unused_080e96c8(s32 a, s32 b) {
  s32 diff = 0x100 - a;
  b += diff;
  diff = (b & 0xFF) + 0x80;
  diff &= 0xFF;
  diff -= 0x80;
  return diff;
}
