#include "inline_hook.h"
#include <string.h>
#include <stdint.h>
#include <mach/mach.h>
#include <mach/vm_map.h>
#include <sys/mman.h>

#define HOOK_SLOT 4
#define TRAMP_SIZE 0x4000

static bool has_pc_relative(const uint32_t *ins) {
    for (int i = 0; i < HOOK_SLOT; i++) {
        uint32_t w = ins[i];
        if ((w & 0x9F000000) == 0x90000000) return true;
        if ((w & 0x9F000000) == 0x10000000) return true;
        if ((w & 0x7C000000) == 0x14000000) return true;
        if ((w & 0xFF000010) == 0x54000000) return true;
        if ((w & 0x7E000000) == 0x34000000) return true;
        if ((w & 0x7E000000) == 0x36000000) return true;
        if ((w & 0x3B000000) == 0x18000000) return true;
    }
    return false;
}

bool hook_check_head(void *target) { return !has_pc_relative((const uint32_t *)target); }

static bool make_writable(void *addr, size_t len) {
    uintptr_t page = (uintptr_t)addr & ~(uintptr_t)0x3FFF;
    size_t size = ((uintptr_t)addr + len - page + 0x3FFF) & ~(size_t)0x3FFF;
    return vm_protect(mach_task_self(), (vm_address_t)page, size, false,
                      VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXECUTE) == KERN_SUCCESS;
}

bool patch_ret(void *target) {
    if (!make_writable(target, 4)) return false;
    ((uint32_t *)target)[0] = 0xD65F03C0;
    __builtin___clear_cache((char *)target, (char *)target + 4);
    return true;
}

bool hook_install(void *target, void *replacement, void **orig_out) {
    if (!target || !replacement) return false;
    if (!hook_check_head(target)) return false;
    void *tramp = mmap(NULL, TRAMP_SIZE, PROT_READ | PROT_WRITE | PROT_EXEC,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (tramp == MAP_FAILED) return false;
    memcpy(tramp, target, 16);
    uint32_t *t = (uint32_t *)((char *)tramp + 16);
    t[0] = 0x58000050;
    t[1] = 0xD61F0200;
    *(uint64_t *)(t + 2) = (uint64_t)target + 16;
    __builtin___clear_cache((char *)tramp, (char *)tramp + 32);
    uint32_t patch[4] = {0x58000050, 0xD61F0200, 0, 0};
    *(uint64_t *)&patch[2] = (uint64_t)replacement;
    if (!make_writable(target, 16)) return false;
    memcpy(target, patch, 16);
    __builtin___clear_cache((char *)target, (char *)target + 16);
    if (orig_out) *orig_out = tramp;
    return true;
}
