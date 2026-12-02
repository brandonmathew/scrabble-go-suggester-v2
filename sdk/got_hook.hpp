#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <link.h>
#include <elf.h>
#include <sys/mman.h>
#include <unistd.h>

namespace gothook {

struct FindCtx { const char* name; ElfW(Addr) base; const ElfW(Phdr)* phdr; int phnum; };

inline int PhdrCb(struct dl_phdr_info* info, size_t, void* data) {
    auto* ctx = (FindCtx*)data;
    if (info->dlpi_name && strstr(info->dlpi_name, ctx->name)) {
        ctx->base = info->dlpi_addr;
        ctx->phdr = info->dlpi_phdr;
        ctx->phnum = info->dlpi_phnum;
        return 1;
    }
    return 0;
}

inline void* PatchImport(const char* libName, const char* funcName, void* replacement) {
    FindCtx ctx{libName, 0, nullptr, 0};
    dl_iterate_phdr(PhdrCb, &ctx);
    if (!ctx.base || !ctx.phdr) return nullptr;

    const ElfW(Dyn)* dyn = nullptr;
    for (int i = 0; i < ctx.phnum; ++i) {
        if (ctx.phdr[i].p_type == PT_DYNAMIC) {
            dyn = (const ElfW(Dyn)*)(ctx.base + ctx.phdr[i].p_vaddr);
            break;
        }
    }
    if (!dyn) return nullptr;

    const ElfW(Sym)* symtab = nullptr;
    const char* strtab = nullptr;
    const ElfW(Rela)* jmprel = nullptr;
    size_t pltrelsz = 0;
    for (const ElfW(Dyn)* d = dyn; d->d_tag != DT_NULL; ++d) {
        switch (d->d_tag) {
            case DT_SYMTAB: symtab = (const ElfW(Sym)*)(ctx.base + d->d_un.d_ptr); break;
            case DT_STRTAB: strtab = (const char*)(ctx.base + d->d_un.d_ptr); break;
            case DT_JMPREL: jmprel = (const ElfW(Rela)*)(ctx.base + d->d_un.d_ptr); break;
            case DT_PLTRELSZ: pltrelsz = d->d_un.d_val; break;
            default: break;
        }
    }
    if (!symtab || !strtab || !jmprel) return nullptr;

    size_t count = pltrelsz / sizeof(ElfW(Rela));
    long pageSize = sysconf(_SC_PAGESIZE);
    for (size_t i = 0; i < count; ++i) {
        const ElfW(Rela)& rel = jmprel[i];
        size_t symIdx = ELF64_R_SYM(rel.r_info);
        const char* name = strtab + symtab[symIdx].st_name;
        if (strcmp(name, funcName) != 0) continue;
        auto* got = (void**)(ctx.base + rel.r_offset);
        uintptr_t page = (uintptr_t)got & ~((uintptr_t)pageSize - 1);
        if (mprotect((void*)page, (size_t)pageSize, PROT_READ | PROT_WRITE) != 0) return nullptr;
        void* original = *got;
        *got = replacement;
        mprotect((void*)page, (size_t)pageSize, PROT_READ);
        return original;
    }
    return nullptr;
}

}
