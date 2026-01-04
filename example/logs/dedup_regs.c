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
match_time(Runc_Ctx* ctx, const char** line, va_list* args)
{
    Time* plex = va_arg(*args, Time*);
    return ctx->rc_match(ctx, line, "{d}:{d}:{d}.{d}", &plex->hour, &plex->min, &plex->sec, &plex->ms);
}

void
runc_initialize(Runc_Ctx* ctx)
{
    ctx->user_types[0] = (Runc_UserType){ .match_func = match_time, .typename = "Time" };
}

void
example_expanded(Runc_Ctx* ctx, const char* line, uint64_t index)
{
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
}

void
example_compressed(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    LogData log = {0};
    if(ctx->rc_match(ctx, &line, "#{x} #{x} {d}/{d} {Time} {Time}",
        &log.thread, &log.checksum, 
        &log.date.day, &log.date.month, 
        &log.server_time, &log.user_time))
    {
        fprintf(ctx->output, "[%llu] LogData(%d/%d) at %d:%d:%d.%d|%d:%d:%d.%d\n", index, log.date.day, log.date.month, 
            log.server_time.hour, log.server_time.min, log.server_time.sec, log.server_time.ms, 
            log.server_time.hour, log.server_time.min, log.server_time.sec, log.server_time.ms);
    }
}

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    //example_expanded(ctx, line, index);
    example_compressed(ctx, line, index);
}