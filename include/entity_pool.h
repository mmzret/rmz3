#ifndef __INCLUDE_ENTITY_POOL_H__
#define __INCLUDE_ENTITY_POOL_H__

#include "entity.h"
#include "types.h"

struct EntityHeader {
  Entity* arr;    // 0x00, Entityの配列の先頭(固定)
  s16 type;       // 0x04, Entityの種類 (= Entity.kind)
  s16 size;       // 0x06, .arrの各要素(Entity)のサイズ
  s16 length;     // 0x08, .arrの要素数(固定)
  s16 remaining;  // 0x0A, .lengthを初期値として徐々に減る
  Entity* cur;    // 0x0C, fnを .arr のどのEntityまで処理したか
  Entity* free;   // 0x10, 空きエントリ
  Entity* tail;   // 0x14, リンクリストの末尾
  Entity* head;   // 0x18, リンクリストの先頭 (ループではこのEntityから処理していく)
  u32 unk[3];     // 0x1C
};
static_assert(sizeof(struct EntityHeader) == 40);

void InitEntityHeader(EntityHeader* h, s8 kind, Entity* arr, s16 size, s16 count);

void _StartEntityListIteration(EntityHeader* h);
static inline Entity* StartEntityListIteration(EntityHeader* h) {
  _StartEntityListIteration(h);
  return h->cur = (h->cur)->next;  // この時点で h->cur = &h->tail なので、 (h->cur)->next で h->head が取れる
}

void _GetEntityList(EntityHeader* h);
static inline Entity* GetEntityList(EntityHeader* h) {
  _GetEntityList(h);
  return h->cur = (h->cur)->next;  // この時点で h->cur = &h->tail なので、 (h->cur)->next で h->head が取れる
}

static inline Entity* GetNextEntity(EntityHeader* h) { return h->cur = (h->cur)->next; }

void* AllocEntityFirst(EntityHeader* h);
void* AllocEntityLast(EntityHeader* h);
void DeleteEntity(Entity* p);
void DeleteEntityEx(EntityHeader* h, Entity* z);

#endif  // __INCLUDE_ENTITY_POOL_H__
