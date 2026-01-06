#include "runc.h"

void
runc_finalize(Runc_Ctx* ctx)
{
    ctx->rc_clean_dir();
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    double value = 0;

    printf("Processing : %s", line);
    if(!ctx->rc_match(ctx, &line, "{f}", &value))
        return;

    //if(value != 0.0)
        printf("[%lu]: %f\n", index, value);
}