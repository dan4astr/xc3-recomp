// Short waits on a memory word with MONITORX/MWAITX (AMD since Excavator, so every Steam Deck; usable in user mode): the
// host core halts until another core writes the monitored cache line or a TSC timeout ends, instead of spinning on PAUSE.
// The sibling hardware thread gets the whole core meanwhile and the package power goes to the GPU.
#pragma once
#include <cpuid.h>
#include <stdint.h>

static inline int cpu_has_mwaitx(void) {
    static int has = -1;   // racy on purpose: every thread computes the same value
    int v = __atomic_load_n(&has, __ATOMIC_RELAXED);
    if (v < 0) {
        unsigned a, b, c = 0, d;
        v = __get_cpuid(0x80000001u, &a, &b, &c, &d) && (c >> 29 & 1);
        __atomic_store_n(&has, v, __ATOMIC_RELAXED);
    }
    return v;
}

// Arm the monitor, then read the word again before cpu_mwaitx: a write in between must not be missed.
static inline void cpu_monitorx(const volatile void *p) {
    __asm__ volatile(".byte 0x0f, 0x01, 0xfa" : : "a"(p), "c"(0), "d"(0) : "memory");
}

// Hint 0: C1. Extension bit 1: the timeout in EBX counts TSC ticks.
static inline void cpu_mwaitx(uint32_t tsc_ticks) {
    __asm__ volatile(".byte 0x0f, 0x01, 0xfb" : : "a"(0), "b"(tsc_ticks), "c"(2) : "memory");
}
