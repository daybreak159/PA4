#include "proc.h"
#include "memory.h"

static void* pf = NULL;

void* new_page(void)
{
    assert(pf < (void*)_heap.end);
    void* p = pf;
    pf += PGSIZE;
    return p;
}

void free_page(void* p) { panic("not implement yet"); }

/* The brk() system call handler. */
int mm_brk(uint32_t new_brk)
{
    if (new_brk == 0) { return 0; }
    if (current == NULL) { return 0; }

    uintptr_t target = PGROUNDUP(new_brk);
    while (current->max_brk < target)
    {
        void* pa = new_page();
        memset(pa, 0, PGSIZE);
        _map(&current->as, (void*)current->max_brk, pa);
        current->max_brk += PGSIZE;
    }
    current->cur_brk = new_brk;
    return 0;
}

void init_mm()
{
    pf = (void*)PGROUNDUP((uintptr_t)_heap.start);
    Log("free physical pages starting from %p", pf);

    _pte_init(new_page, free_page);
}
