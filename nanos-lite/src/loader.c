#include "common.h"
#include "fs.h"
#include "memory.h"
#include "proc.h"

#define DEFAULT_ENTRY ((void*)0x8048000)

uintptr_t loader(_Protect* as, const char* filename)
{
    int fd = fs_open(filename, 0, 0);
    size_t file_size = fs_filesz(fd);

    uintptr_t va_start = (uintptr_t)DEFAULT_ENTRY;
    uintptr_t va_end   = va_start + file_size;

    for (uintptr_t va = va_start; va < va_end; va += PGSIZE)
    {
        void* pa = new_page();
        memset(pa, 0, PGSIZE);
        if (as != NULL) { _map(as, (void*)va, pa); }

        size_t page_off = va - va_start;
        size_t len      = file_size - page_off;
        if (len > PGSIZE) { len = PGSIZE; }
        fs_read(fd, pa, len);
    }

    fs_close(fd);

    if (current != NULL)
    {
        current->cur_brk = va_end;
        current->max_brk = PGROUNDUP(va_end);
    }
    return (uintptr_t)DEFAULT_ENTRY;
}
