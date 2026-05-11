#include "arch/context.h"
#include "arch/inst.h"

#define CODE_SEGMENT 0x08
#define DATA_SEGMENT 0x10

void context_init(struct context* ctx, uintptr_t entry, void* stack, size_t stack_size, uintptr_t arg) {
    ctx->rip = entry;
    ctx->cs = CODE_SEGMENT;
    ctx->rflags = rflags_get();
    ctx->rsp = (uintptr_t)stack + stack_size;
    ctx->rbp = ctx->rsp;
    ctx->ss = DATA_SEGMENT;
    ctx->ds = DATA_SEGMENT;
    ctx->es = DATA_SEGMENT;
    ctx->fs = DATA_SEGMENT;
    ctx->gs = DATA_SEGMENT;
    ctx->rdi = arg;
}
