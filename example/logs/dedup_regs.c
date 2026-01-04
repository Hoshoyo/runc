#include "runc.h"

typedef struct {
    int day;
    int month;
} Date;

typedef struct {
    int hour, min, sec, ms;
} Time;

typedef struct {
    const char* data;
    int length;
} String;

typedef struct {
    uint64_t thread;
    uint64_t checksum;
    Date     date;
    Time     server_time;
    Time     user_time;
    String   log_type;
    String   log_data;
} LogData;

bool
match_time(Runc_Ctx* ctx, const char** line, va_list args)
{
    if(ctx->rc_match(ctx, line, "{d}:{d}:{d}.{d}"))
    {
        
    }
    return false;
}

void
runc_initialize(Runc_Ctx* ctx)
{
    ctx->user_types[0] = (Runc_UserType){ .match_func = match_time, .typename = "Time" };
    fprintf(ctx->output, "Initialized\n");
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
#if 0
    LogData log = {0};
    if(ctx->rc_match(ctx, &line, "#{x} #{x} {d}/{d} {d}:{d}:{d}.{d} | {d}:{d}:{d}.{d} : #Log#{id} {*}\n",
        &log.thread, &log.checksum, 
        &log.date.day, &log.date.month,
        &log.server_time.hour, &log.server_time.min, &log.server_time.sec, &log.server_time.ms,
        &log.user_time.hour, &log.user_time.min, &log.user_time.sec, &log.user_time.ms,
        &log.log_type.data, &log.log_type.length,
        &log.log_data.data, &log.log_data.length))
    {
        fprintf(ctx->output, "[%llu] LogData(%d/%d): %.*s", index, log.date.day, log.date.month, log.log_data.length, log.log_data.data);
    }
#else
    LogData log = {0};
    if(ctx->rc_match(ctx, &line, "#{x} #{x} {d}/{d} {Time}",
        &log.thread, &log.checksum, 
        &log.date.day, &log.date.month))
    {
        fprintf(ctx->output, "[%llu] LogData(%d/%d)\n", index, log.date.day, log.date.month);
    }
#endif
}