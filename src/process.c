#include "process.h"

#include "global.h"

// 各 Process の sp
static const u16 sProcessStackPointerOffsets[3] = {
    (u16)offsetof(ProcessManager, stack[1248]),
    (u16)offsetof(ProcessManager, stack[3552]),
    (u16)offsetof(ProcessManager, stack[4832]),
};  // 0x08338CA0

/*
  Process(s) 中に RunScheduler のspを退避しておくためのもの e.g. 03007d58

  sp -> r4
        r5
        r6
        r7
        r8
        r9
        r10
        r11
        lr  // e.g. 08002253
*/
static void* StackFramePointer;  // 0x02000000

static u32 sUnkValue = 0;  // 0x020014E0

void CallProcess(Process* proc, void* fn, void* sp, void* pSp);

/*
処理内容:
  1. r13 = StackFramePointer (0x02000000)
  2. r4,r5,r6,r7,r8,r9,r10,r11 を pop (r13 が r0 なことに注意)
  3. r3 (値: 08002253) を pop し lr　に格納して lr (08002253) にジャンプ
*/
void ReturnToScheduler(void*);

/*
現在の実行状況を保存して、callProcess からリターンする関数
次にこの Process が実行される際は、 lr (この関数の戻り先) から再開される

1. r4,r5,r6,r7,r8,r9,r10,r11 を push
2. *fn = lr, *sp = r13
3. r13 = wStackPointer
4. r4,r5,r6,r7,r8,r9,r10,r11 を pop (spが StackFramePointer になっていることに注意)
5. r3(callProcessのlr) を pop し、callProcess の呼び出し元へリターン
*/
void returnCallProcess(u32* fn, u32* sp, void* lr);

ProcessManager gProcessManager;  // 0x03001760

void clear0x020014e0(void) { sUnkValue = 0; }

void InitScheduler(bool32 ok) {
  s32 i;
  Process* proc = &gProcessManager.processes[0];
  gProcessManager.masterFrame = 0;
  gProcessManager.systemOK = ok;
  StackFramePointer = NULL;
  for (i = 0; i < 3; i++, proc = &proc[1]) {
    proc->status = PROCESS_DISABLED;
  }
}

/*
  0x080021f4
  Returnされることはない
  いわゆるUnixのスケジューラ的な役割
  Process を見ていって、実行可能なものがあったら、そっちに処理を渡す
  Process が自発的に Process を中断するとここに処理が戻る

  実際の処理内容は
    - 1. Process_SoftReset or Process_Intro or Process_Game を実行
    - 2. Process_System を実行
    -  a. PPU に関わらない処理を実行
    -  b. VBlank(ly=161) までビジーループで待機
    -  c. PPU 関連の処理を実行
    - 3. 1に戻る (ly=0 まで待機とかはしないで、すぐに1に戻る)
*/
void RunScheduler(void) {
  Process* proc;
  do {
    gProcessManager.procID = 0;
    proc = gProcessManager.processes;
    do {
      if ((proc->status & (PROCESS_DISABLED | PROCESS_DISABLED_08)) == 0) {
        if (proc->status & PROCESS_SLEEP) {
          if ((proc->sleep == 0 || (--proc->sleep == 0))) {
            proc->status = PROCESS_OK;
          }
        }
        if (proc->status == PROCESS_OK) {
          if (proc->doReset) {
            ResetProcess(gProcessManager.procID, proc->fn);
          }
          CallProcess(proc, proc->fn, proc->sp, &StackFramePointer);
        }
      }
      gProcessManager.procID++;
      proc++;
    } while (gProcessManager.procID < 3);

    gProcessManager.masterFrame++;
  } while (gProcessManager.systemOK);
}

// Processes 全てに対して、 RunScheduler でスケジューリングされないようにする
static void unused_DisableAllProcesses(void) {
  Process* proc = gProcessManager.processes;
  s32 i = 0;
  do {
    if (proc->status != PROCESS_DISABLED) {
      disableProcess(i);
    }
    i++;
    proc = &proc[1];
  } while (i < 3);
}

void ResetProcess(s32 i, void* fn) {
  Process* p = &gProcessManager.processes[i];
  p->fn = fn;
  p->sp = (u16*)(&gProcessManager.stack[sProcessStackPointerOffsets[i]]);
  p->sleep = 0;
  p->doReset = FALSE;
  p->status = PROCESS_OK;
}

/*
  Processの処理を中断して、スケジューリングに処理を戻す
  Processを終了するわけではない。次のスケジューリングのときにこの関数の lr 部分から再開
*/
void SwitchProcess(bool32 b) {
  Process* p = &gProcessManager.processes[gProcessManager.procID];
  if (b) {
    p->sleep = b;
    p->status = PROCESS_SLEEP;
    returnCallProcess((u32*)&p->fn, (u32*)&p->sp, StackFramePointer);
  }
}

// Process_System を中断し、別の Process を(可能なら)実行させる
void InterruptSystemProcess(Process* p, bool32 b) {
  if (b) {
    p->sleep = b;
    p->status = PROCESS_SLEEP;
    returnCallProcess((u32*)&p->fn, (u32*)&p->sp, StackFramePointer);
  }
}

/*
  プロセスを終了する
  proc->doReset が true でないならスケジューリングされることは以後ない
*/
void ExitProcess(void) {
  Process* p = &gProcessManager.processes[gProcessManager.procID];
  p->status = PROCESS_DISABLED;
  returnCallProcess((u32*)&p->fn, (u32*)&p->sp, StackFramePointer);
}

// RunScheduler で Process がスケジューリングされないようにする
void disableProcess(s32 i) {
  Process* p = &gProcessManager.processes[i];
  if (p->status != PROCESS_DISABLED) {
    p->status = PROCESS_DISABLED;
  }
}

/*
  現在のProcess の処理内容を fn に置き換える
  Unix の fork, exec の exec と処理が似ているため、execと命名
*/
void exec(void* fn) {
  Process* p = &gProcessManager.processes[gProcessManager.procID];
  p->doReset = TRUE;
  p->fn = fn;
  ReturnToScheduler(StackFramePointer);
}

void FUN_080023e0(s32 i) {
  Process* p = &gProcessManager.processes[i];
  if (p->status != PROCESS_DISABLED) {
    p->status |= PROCESS_DISABLED_08;
  }
}

void FUN_08002400(s32 i) {
  Process* p = &gProcessManager.processes[i];
  if ((p->status != PROCESS_DISABLED) && (p->status & PROCESS_DISABLED_08)) {
    p->status &= ~PROCESS_DISABLED_08;
  }
}

// Process の ofs 12..15 (例: 03002a74..03002a77) を 0クリア
void FUN_08002428(Process* p) {
  s32 i;
  u16* unk_10 = (u16*)p->unk_10;
  for (i = 0; i < 4; i++) {
    p->unk_0c[i] = 0;
    unk_10[i] = 0;
  }
}
