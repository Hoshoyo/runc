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
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    double value = 0;
    String name = {.data = "123"};
    if(!ctx->rc_match(ctx, &line, "#define {Name} ", &name))
        return;

    if(line[0] == '0' && line[1] == 'x')
        return;

    if(ctx->rc_match(ctx, &line, "{f}", &value))
    {
        fprintf(ctx->output, "[%llu]: Name: %.*s %f\n", index, name.length, name.data, value);
    }
}