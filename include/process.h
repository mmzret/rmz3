#ifndef __INCLUDE_PROCESS_H__
#define __INCLUDE_PROCESS_H__

#include "gba/gba.h"

// Process.status
#define PROCESS_DISABLED (1 << 0)
#define PROCESS_OK (1 << 1)
#define PROCESS_SLEEP (1 << 2)
#define PROCESS_DISABLED_08 (1 << 3)

// RunScheduler でスケジューリングされる処理 Unixのプロセスに近い
typedef struct Process {
  u8 status;      // 0x00
  bool8 doReset;  // 0x01, true なら Process がスケジューリングされる直前に 080022b0 が呼び出される
  s16 sleep;      // 0x02, フレームごとにデクリメントされていき、0になったら Process が実行される
  void* fn;       // 0x04, Process がスケジューリングされる際に 実際に行う処理
  u16* sp;        // 0x08, この Process 用の sp
  u8 unk_0c[4];   // 0x0C
  u8 unk_10[8];   // 0x10
} Process;        // 24 bytes
static_assert(sizeof(Process) == 24);

typedef struct ProcessManager {
  u8 stack[1248 + 2304 + 1280 + 32];  // 0x0000, Stack buffer for Proc N
  u32 masterFrame;                    // 0x1300, ゲーム起動してから経過したフレーム(ソフトリセットしてもクリアされない)
  bool32 systemOK;                    // 0x1304, Falseにするとゲームがクラッシュ
  Process processes[3];               // 0x1308
  u32 procID;                         // 0x1350, 現在実行されている .processes の idx(0, 1, 2)
  u8 _[12];                           // 0x1354
} ProcessManager;                     // 4960 bytes
static_assert(sizeof(ProcessManager) == 4960);

extern ProcessManager gProcessManager;  // 0x03001760

void clear0x020014e0(void);
void InitScheduler(bool32 ok);
void RunScheduler(void);
void ResetProcess(s32 i, void* fn);
void Process_SoftReset(Process* _);
void exec(void* fn);
void SwitchProcess(bool32 b);
void ExitProcess(void);
void disableProcess(s32 i);
void FUN_08002428(Process* p);
void InterruptSystemProcess(Process* p, bool32 b);

#endif  // __INCLUDE_PROCESS_H__
