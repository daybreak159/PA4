#include "nemu.h"
#include "device/mmio.h"
#include "memory/mmu.h"

#define PMEM_SIZE (128 * 1024 * 1024)

#define pmem_rw(addr, type)                                                         \
    *(type*)({                                                                      \
        Assert(addr < PMEM_SIZE, "physical address(0x%08x) is out of bound", addr); \
        guest_to_host(addr);                                                        \
    })

uint8_t pmem[PMEM_SIZE];

/* Memory accessing interfaces */

uint32_t paddr_read(paddr_t addr, int len)
{
    int map_NO = is_mmio(addr);
    if (map_NO != -1) { return mmio_read(addr, len, map_NO); }
    return pmem_rw(addr, uint32_t) & (~0u >> ((4 - len) << 3));
}

void paddr_write(paddr_t addr, int len, uint32_t data)
{
    int map_NO = is_mmio(addr);
    if (map_NO != -1)
    {
        mmio_write(addr, len, data, map_NO);
        return;
    }
    memcpy(guest_to_host(addr), &data, len);
}

static inline bool paging_enabled()
{
    CR0 cr0 = {.val = cpu.CR0};
    return cr0.protect_enable && cr0.paging;
}

static paddr_t page_translate(vaddr_t addr, bool is_write)
{
    if (!paging_enabled()) { return addr; }

    CR3     cr3      = {.val = cpu.CR3};
    paddr_t pdir     = cr3.page_directory_base << 12;
    paddr_t pde_addr = pdir + (((addr >> 22) & 0x3ff) * sizeof(PDE));
    PDE     pde      = {.val = paddr_read(pde_addr, 4)};
    Assert(pde.present, "Page Directory Entry not present: va=0x%08x pde=0x%08x", addr, pde.val);
    if (!pde.accessed)
    {
        pde.accessed = 1;
        paddr_write(pde_addr, 4, pde.val);
    }

    paddr_t ptab     = pde.page_frame << 12;
    paddr_t pte_addr = ptab + (((addr >> 12) & 0x3ff) * sizeof(PTE));
    PTE     pte      = {.val = paddr_read(pte_addr, 4)};
    Assert(pte.present, "Page Table Entry not present: va=0x%08x pte=0x%08x", addr, pte.val);
    bool update = false;
    if (!pte.accessed)
    {
        pte.accessed = 1;
        update       = true;
    }
    if (is_write && !pte.dirty)
    {
        pte.dirty = 1;
        update    = true;
    }
    if (update) { paddr_write(pte_addr, 4, pte.val); }

    return (pte.page_frame << 12) | (addr & PAGE_MASK);
}

uint32_t vaddr_read(vaddr_t addr, int len)
{
    Assert(len == 1 || len == 2 || len == 4, "unsupported read length %d", len);
    if ((addr & PAGE_MASK) + len <= PAGE_SIZE) { return paddr_read(page_translate(addr, false), len); }

    int      len1 = PAGE_SIZE - (addr & PAGE_MASK);
    int      len2 = len - len1;
    uint32_t low  = paddr_read(page_translate(addr, false), len1);
    uint32_t high = paddr_read(page_translate(addr + len1, false), len2);
    return low | (high << (len1 * 8));
}

void vaddr_write(vaddr_t addr, int len, uint32_t data)
{
    Assert(len == 1 || len == 2 || len == 4, "unsupported write length %d", len);
    if ((addr & PAGE_MASK) + len <= PAGE_SIZE)
    {
        paddr_write(page_translate(addr, true), len, data);
        return;
    }

    int len1 = PAGE_SIZE - (addr & PAGE_MASK);
    int len2 = len - len1;
    paddr_write(page_translate(addr, true), len1, data);
    paddr_write(page_translate(addr + len1, true), len2, data >> (len1 * 8));
}
