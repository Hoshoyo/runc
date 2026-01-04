#include "runc.h"

typedef struct {
    const char* data;
    int length;
} String;

bool
match_name(Runc_Ctx* ctx, const char** line, va_list* args)
{
    String* id = va_arg(*args, String*);
    return ctx->rc_match(ctx, line, "{id}", &id->data, &id->length);
}

void
runc_initialize(Runc_Ctx* ctx)
{
    ctx->user_types[0] = (Runc_UserType){ .match_func = match_name, .typename = "Name" };

    fprintf(ctx->output, "#include <stdio.h>\n\nint main() {\n");
}

void
runc_finalize(Runc_Ctx* ctx)
{
    fprintf(ctx->output, "\n  return 0;\n}");
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    double value = 0;
    String name = {0};
    if(!ctx->rc_match(ctx, &line, "#define {Name} {f}", &name, &value))
        return;
    fprintf(ctx->output, "  double %.*s = %f;\n", name.length, name.data, value);

    
}