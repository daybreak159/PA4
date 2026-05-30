#include "common.h"

extern _RegSet* do_syscall(_RegSet* r);
extern _RegSet* schedule(_RegSet* prev);

static _RegSet* do_event(_Event e, _RegSet* r)
{
    static int irq_time_count = 0;

    switch (e.event)
    {
        case _EVENT_SYSCALL:
            r = do_syscall(r);
            return r;
        case _EVENT_TRAP: return schedule(r);
        case _EVENT_IRQ_TIME:
            irq_time_count++;
            if (irq_time_count % 100 == 0) { printf("event: IRQ_TIME\n"); }
            return schedule(r);
        default: panic("Unhandled event ID = %d", e.event);
    }

    return r;
}

void init_irq(void) { _asye_init(do_event); }
