#include "entity_pool.h"

static EntityHeader* pCurEntityHeader;

void InitEntityHeader(EntityHeader* h, s8 kind, Entity* arr, s16 size, s16 count) {
  h->arr = arr;
  h->type = kind;
  h->size = size;
  h->length = count;
  h->head = (Entity*)&h->tail;
  h->tail = (Entity*)&h->tail;
  h->free = NULL;
  h->remaining = count;

  // e.g.
  // gSolids[0].prev = h->free; // NULL
  // gSolids[1].prev = &gSolids[0];
  // gSolids[2].prev = &gSolids[1];
  // ...
  // gSolids[21].prev = &gSolids[20], h->free = &gSolids[21];
  for (; count > 0; --count) {
    arr->prev = h->free;
    h->free = arr;
    arr->kind = kind;
    arr = (Entity*)((void*)arr + size);
  }
}

// 0x08006F24
static void Unused_ResetEntityHeader(EntityHeader* h) {
  s8 t = h->type;
  s16 size = h->size;
  InitEntityHeader(h, t, h->arr, size, h->length);
}

// 0x08006F44
void _StartEntityListIteration(EntityHeader* h) {
  pCurEntityHeader = h;
  h->cur = (Entity*)&h->tail;  // h->cur = {h->tail, h->head} なので、 (h->cur)->next で h->head が取れる
}

void _GetEntityList(EntityHeader* h) {
  h->cur = (Entity*)&h->tail;  // h->cur = {h->tail, h->head} なので、 (h->cur)->next で h->head が取れる
  return;
}

// 0x08006F5C
// Alloc entity as Entity linklist FIRST entry (こっちで追加したEntityが最初に処理される)
void* AllocEntityFirst(EntityHeader* h) {
  Entity* p = h->free;  // 1st: p = &gSolids[21];, 2nd: p = &gSolids[20]
  if (p != NULL) {
    h->free = p->prev;  // 1st: h->free = &gSolids[20];, 2nd: h->free = &gSolids[19];
    h->remaining--;

    p->prev = (Entity*)&h->tail;  // 1st: gSolids[21].prev = &h->tail, 2nd: gSolids[20].prev = &h->tail
    p->next = h->head;            // 1st: gSolids[21].next = &h->tail, 2nd: gSolids[20].next = &gSolids[21]
    (h->head)->prev = p;          // 1st: (h->head)->prev = &gSolids[21], 2nd: gSolids[21].prev = &gSolids[20]
    h->head = p;                  // 1st: h->head = &gSolids[21], 2nd: h->head = &gSolids[20]

    *(u16*)&p->flags = 0;
    *(u32*)&p->mode = 0;
    *(u32*)&p->work = 0;
  }
  return (void*)p;
}

// 0x08006F90
// Alloc entity as Entity linklist LAST entry (こっちで追加したEntityが最後に処理される)
void* AllocEntityLast(EntityHeader* h) {
  Entity* p;

  p = h->free;
  if (p != NULL) {
    h->free = p->prev;
    h->remaining--;

    p->next = (Entity*)&h->tail;
    p->prev = h->tail;
    (h->tail)->next = p;
    h->tail = p;

    *(u16*)&p->flags = 0;
    *(u32*)&p->mode = 0;
    *(u32*)&p->work = 0;
  }
  return (void*)p;
}

static Entity* unused_08006fc4(Entity* p) {
  Entity* s;
  EntityHeader* h;

  h = pCurEntityHeader;
  s = pCurEntityHeader->free;
  if (s != NULL) {
    pCurEntityHeader->free = s->prev;
    h->remaining--;
    s->prev = p->prev;
    s->next = p;
    p->prev->next = s;
    p->prev = s;
    *(u16*)&s->flags = 0;
    *(u32*)&s->mode = 0;
    *(u32*)&s->work = 0;
  }
  return s;
}

static Entity* unused_08006ffc(Entity* p) {
  Entity* s;
  EntityHeader* h;

  h = pCurEntityHeader;
  s = pCurEntityHeader->free;
  if (s != NULL) {
    pCurEntityHeader->free = s->prev;
    h->remaining--;
    s->next = p->next;
    s->prev = p;
    p->next->prev = s;
    p->next = s;
    *(u16*)&s->flags = 0;
    *(u32*)&s->mode = 0;
    *(u32*)&s->work = 0;
  }
  return s;
}

// EntityHeader の配列から不要なEntityを取り除く
void DeleteEntity(Entity* p) {
  EntityHeader* h;

  (p->next)->prev = p->prev;
  (p->prev)->next = p->next;
  h = pCurEntityHeader;
  p->prev = pCurEntityHeader->free;
  h->free = p;
  h->remaining++;
}

// DeleteEntity の EntityHeader* を引数で受け取るバージョン
void DeleteEntityEx(EntityHeader* h, Entity* p) {
  (p->next)->prev = p->prev;
  (p->prev)->next = p->next;
  p->prev = h->free;
  h->free = p;
  h->remaining++;
}
