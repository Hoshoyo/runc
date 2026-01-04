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

void
runc_command(Runc_Ctx* ctx, const char* line, uint64_t index)
{
    LogData log = {0};
    if(ctx->rc_match(ctx, line, "#{x} #{x} {d}/{d} {d}:{d}:{d}.{d} | {d}:{d}:{d}.{d} : #Log#{id} {*}\n",
        &log.thread, &log.checksum, 
        &log.date.day, &log.date.month,
        &log.server_time.hour, &log.server_time.min, &log.server_time.sec, &log.server_time.ms,
        &log.user_time.hour, &log.user_time.min, &log.user_time.sec, &log.user_time.ms,
        &log.log_type.data, &log.log_type.length,
        &log.log_data.data, &log.log_data.length))
    {
        fprintf(ctx->output, "[%llu] LogData(%d/%d): %.*s", index, log.date.day, log.date.month, log.log_data.length, log.log_data.data);
    }

    //runc_match(ctx, line, "#define 0x{%x} 0x{%x}")

    //fprintf(ctx->output, "[%llu]: hex: 0x%llx | 0x%llx, Date: %d/%d\n", index, h1, h2, day, month);
}