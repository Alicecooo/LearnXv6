// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"


void freerange(void *pa_start, void *pa_end);


extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} freeelists[NCPU];



void
kinit()
{
  for(int i = 0; i< NCPU; i++){
    initlock(&freeelists[i].lock, "kmem");
  }
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE){  
   
  push_off();
  int a = cpuid();
  

  acquire(&freeelists[a].lock);
  struct run *r = (struct run*)p;
  r->next = freeelists[a].freelist;
  freeelists[a].freelist = r;
  
  release(&freeelists[a].lock);
  pop_off();
 
  }
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");


  r = (struct run*)pa;
 
  
  push_off();
  int c = cpuid();
  pop_off();

 
  memset(pa, 1, PGSIZE); 
 
  acquire(&freeelists[c].lock);
  r->next = freeelists[c].freelist;
  freeelists[c].freelist = r;
  release(&freeelists[c].lock);
  

}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
    struct run *r = 0;
    push_off();
    int a = cpuid();  
   
  
    acquire(&freeelists[a].lock);
    r = freeelists[a].freelist;
    if (r) {
        freeelists[a].freelist = r->next;
    }
    release(&freeelists[a].lock);

      
    if (r == 0) {
        int cnt = 16; 
        struct run *head = 0, *tail = 0;

        for (int i = 0; i < NCPU && cnt > 0; i++) {
            int next = (a + i) % NCPU;
            if (next == a) continue;

            acquire(&freeelists[next].lock);
            struct run *p = freeelists[next].freelist;
            while (p && cnt > 0) {
          
                if (!head) head = p;
                if (tail) tail->next = p;
                tail = p;

                p = p->next;
                cnt--;
            }
  
            freeelists[next].freelist = p;
            release(&freeelists[next].lock);
        }

     
        if (head) {
            r = head; 
        
            acquire(&freeelists[a].lock);
            tail->next = freeelists[a].freelist;
            freeelists[a].freelist = r->next;
            release(&freeelists[a].lock);
            r->next = 0; 
        }
    }

 
    if (r) {
        memset((char*)r, 5, PGSIZE);
    }

    pop_off(); 
    return (void*)r;
}


