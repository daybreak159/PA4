#include "cpu/exec.h"
#include "memory/mmu.h"

void raise_intr(uint8_t NO, vaddr_t ret_addr)
{
    rtl_li(&t0, cpu.eflags);
    rtl_push(&t0);
    rtl_push(&cpu.cs);
    rtl_li(&t0, ret_addr);
    rtl_push(&t0);
    cpu.IF = 0;

    vaddr_t gate_addr = cpu.idtr.base + NO * 8;
    Assert(gate_addr + 7 <= cpu.idtr.base + cpu.idtr.limit, "interrupt vector 0x%02x is out of IDT limit", NO);

    uint32_t offset_low  = vaddr_read(gate_addr, 2);
    uint32_t offset_high = vaddr_read(gate_addr + 6, 2);
    decoding.is_jmp  = 1;
    decoding.jmp_eip = (offset_high << 16) | offset_low;
}

void dev_raise_intr() { cpu.INTR = true; }
