#include <iostream>
#include "runc.h"

void
runc_initialize(Runc_Ctx* ctx)
{
    fprintf(ctx->output, "Initialized runc correctly\n");
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    char c = ctx->rc_parse_char(&line);
    if(c != '#') return;
    uint64_t h1 = ctx->rc_parse_uint64_hex(&line);
    
    ctx->rc_parse_whitespace(&line);

    c = ctx->rc_parse_char(&line);
    if(c != '#') return;
    uint64_t h2 = ctx->rc_parse_uint64_hex(&line);

    fprintf(ctx->output, "[%llu]: First char: %c, hex: 0x%llx | 0x%llx\n", index, c, h1, h2);
}