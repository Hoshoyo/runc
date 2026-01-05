#include "runc.h"

void
runc_finalize(Runc_Ctx* ctx)
{
    ctx->rc_clean_dir();
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    const char* name = 0;
    int name_size = 0;
    const char* data = 0;
    int data_len = 0;

    const char* all = line;

    if(!ctx->rc_match(ctx, &line, "#define {id}{*}", &name, &name_size, &data, &data_len))
        return;

    //fprintf(ctx->output, "[%lld] %.*s %.*s\n", index, name_size, name, data_len, data);
    fprintf(ctx->output, "[%lld] %s", index, all);
}