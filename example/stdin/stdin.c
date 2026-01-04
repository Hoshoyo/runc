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
    double value = 0;

    if(!ctx->rc_match(ctx, &line, "#define {id} {f}", &name, &name_size, &value))
        return;

    fprintf(ctx->output, "%f\n", value);
}