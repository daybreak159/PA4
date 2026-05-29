#include "proc.h"

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC];
static int nr_proc = 0;
PCB*       current = NULL;
static int current_game = 0;
static int sched_count  = 0;
static uintptr_t last_as_ptr = 0;

uintptr_t loader(_Protect* as, const char* filename);

void load_prog(const char* filename)
{
    int i = nr_proc++;
    assert(i < MAX_NR_PROC);
    _protect(&pcb[i].as);
    PCB* prev_current = current;
    current = &pcb[i];

    uintptr_t entry = loader(&pcb[i].as, filename);

    _Area stack;
    stack.start = pcb[i].stack;
    stack.end   = stack.start + sizeof(pcb[i].stack);

    pcb[i].tf = _umake(&pcb[i].as, stack, stack, (void*)entry, NULL, NULL);
    current   = prev_current;
}

void switch_current_game(void)
{
    current_game = (current_game == 0) ? 2 : 0;
    Log("current_game=%d", current_game);
}

_RegSet* schedule(_RegSet* prev)
{
    if (current != NULL && prev != NULL) { current->tf = prev; }
    if (nr_proc == 0) { return prev; }

    if (nr_proc >= 3)
    {
        sched_count++;
        if (current != &pcb[current_game] || sched_count % 80 != 0) { current = &pcb[current_game]; }
        else { current = &pcb[1]; }
    }
    else if (nr_proc >= 2)
    {
        sched_count++;
        if (current != &pcb[0] || sched_count % 80 != 0) { current = &pcb[0]; }
        else { current = &pcb[1]; }
    }
    else { current = &pcb[0]; }

    if ((uintptr_t)current->as.ptr != last_as_ptr)
    {
        last_as_ptr = (uintptr_t)current->as.ptr;
        Log("ptr=0x%x", (uint32_t)last_as_ptr);
    }
    _switch(&current->as);
    return current->tf;
}
