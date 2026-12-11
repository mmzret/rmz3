#include "input.h"

#include "gba/gba.h"
#include "global.h"

InputState gInput[2];  // 0x02001EB0

static void Input_InitStates(void);
static void Input_UpdateState(InputState*, s32);
static void Input_ResetState(InputState*);

void Input_Init(void) {
  Input_InitStates();
  Input_Update();
}

static void Input_InitStates(void) {
  s32 i;
  for (i = 0; i < 2; i++) {
    InputState* p = &gInput[i];
    Input_ResetState(p);
    p->repeatDelay = 24;
    p->repeatInterval = 4;
  }
}

void Input_Update(void) {
  s32 i;
  for (i = 0; i < 2; i++) {
    Input_UpdateState(&gInput[i], i);
  }
}

static void Input_UpdateState(InputState* p, s32 index) {
  s16 i;
  s64 pressed;

  p->prevHeld = p->held;
  if (index != 0) {  // gInput[1] は実際のキー入力を読まない
    p->connected = 0;
    return;
  }

  p->connected = 1;
  p->held = ~REG_KEYINPUT;
  p->pressed = p->held & ~p->prevHeld;
  p->repeat = 0;

  for (i = 0; i < 10; i++) {
    if (p->held & (1 << i)) {
      if (p->repeatTimers[i] == 0) {
        p->repeat |= 1 << i;
        pressed = p->pressed >> i;
        p->repeatTimers[i] = (pressed & 1) ? p->repeatDelay : p->repeatInterval;
      }
      p->repeatTimers[i]--;
    } else {
      p->repeatTimers[i] = 0;
    }
  }
}

static void Input_ResetState(InputState* p) {
  p->connected = 0;
  p->repeat = 0;
  p->pressed = 0;
  p->prevHeld = 0;
  p->held = 0;
  *(u32*)(&p->repeatTimers[0]) = *(u32*)(&p->repeatTimers[4]) = 0;
  *(u16*)(&p->repeatTimers[8]) = 0;
}
