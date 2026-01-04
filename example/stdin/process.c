#include "runc.h"

void
runc_finalize(Runc_Ctx* ctx)
{
    //ctx->rc_clean_dir();
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    double value = 0;

    if(!ctx->rc_match(ctx, &line, "{f}", &value))
        return;

    if(value != 0.0)
        fprintf(ctx->output, "[%lld]: %f\n", index, value);
}