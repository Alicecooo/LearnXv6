// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

#define num (PHYSTOP / PGSIZE)

void freerange(void* pa_start, void* pa_end);

extern char end[];  // first address after kernel.
                    // defined by kernel.ld.

struct run {
  struct run* next;
};

struct {
  struct spinlock lock;
  struct run* freelist;
} kmem;

struct {
  struct spinlock cowlock;
  int index[num];
} indexcow;

void kinit() {
  initlock(&kmem.lock, "kmem");
  initlock(&indexcow.cowlock, "indexcow");
  freerange(end, (void*)PHYSTOP);
}

void freerange(void* pa_start, void* pa_end) {
  char* p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for (int i = 0; i < num; i++) {
    indexcow.index[i] = 1;
  }
  for (; p + PGSIZE <= (char*)pa_end; p += PGSIZE) {
    kfree(p);
  }
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void kfree(void* pa) {
  struct run* r;

  if (((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP) panic("kfree");

  // Fill with junk to catch dangling refs.
  uint64 idx = (uint64)pa / PGSIZE;

  // 引用计数-1，若减为0，释放
  acquire(&indexcow.cowlock);
  --indexcow.index[idx];
  if (indexcow.index[idx] > 0) {
    release(&indexcow.cowlock);
    return;
  }
  release(&indexcow.cowlock);

  r = (struct run*)pa;

  memset(pa, 1, PGSIZE);

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// 调整引用计数+1
void icow(uint64 pa) {
  uint64 idx = pa / PGSIZE;
  acquire(&indexcow.cowlock);
  ++indexcow.index[idx];
  release(&indexcow.cowlock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void* kalloc(void) {
  struct run* r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r) kmem.freelist = r->next;
  release(&kmem.lock);

  uint64 idx;
  if (r) {
    idx = (uint64)r / PGSIZE;
    acquire(&indexcow.cowlock);
    indexcow.index[idx] = 1;
    release(&indexcow.cowlock);
  } else
    return 0;
  memset((char*)r, 5, PGSIZE);  // fill with junk
  return (void*)r;
}

// 获取引用计数
uint64 getsubindex(uint64 pa) {
  acquire(&indexcow.cowlock);
  uint64 idx = --indexcow.index[pa / PGSIZE];
  release(&indexcow.cowlock);
  return idx;
}

uint64 getindex(uint64 pa) {
  acquire(&indexcow.cowlock);
  uint64 idx = indexcow.index[pa / PGSIZE];
  release(&indexcow.cowlock);
  return idx;
}