// TODO(psv): accept function name as parameter

#define NOB_IMPLEMENTATION
#include <nob.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#ifdef __linux__
#include <limits.h>
#include <dlfcn.h>
#include <errno.h>
#endif

#define RUNC_API
#include "runc.h"

#define HPA_IMPLEMENTATION
#include "hpa.h"

#define USE_CLANG 1

void (*i_runc_initialize)(Runc_Ctx* user);
void (*i_runc_finalize)(Runc_Ctx* user);
void (*i_runc_command)(Runc_Ctx* ctx, const char* line, uint64_t index);

typedef void runc_initialize_t(Runc_Ctx*);
typedef void runc_finalize_t(Runc_Ctx*);
typedef void runc_command_t(Runc_Ctx*, const char*, uint64_t);

bool
is_whitespace(char c)
{
    return (c == ' ') || (c == '\t') || (c == '\r');
}

static char 
rc_parse_char(const char** stream)
{
	const char* at = *stream;
    char result = *at;
	*stream = at + 1;
	return result;
}

bool
runc_match_struct(Runc_Ctx* ctx, const char** in_line, char* pattern, void* in_output)
{
    #define MIN(A, B) (((A) < (B)) ? (A) : (B))
    #define NEXT_FIELD(FIELDSIZE) do { \
        uint64_t alignment = MIN(sizeof(void*), (FIELDSIZE)); \
        uint64_t summed = ((alignment - (total_size % alignment)) % alignment); \
        output += summed + (FIELDSIZE); \
        total_size += summed + (FIELDSIZE); \
    } while(0)

    char* output = (char*)in_output;

    const char* line = *in_line;

    char* start_out = output;

    uint64_t total_size = 0;

    for (char* at = pattern; *at; ++at)
    {
        char c = *at;
        switch (c)
        {
        case ' ': case '\t': case '\r': {
            if (!is_whitespace(*line))
                return false;
            while (is_whitespace(*line))
                line++;
        } break;
        case '{': {
            at++;
            const char* id = at;

            int id_len = (*at == '*') ? at++, 1 : ctx->rc_parse_identifier((const char**)&at);
            if (id_len <= 0)
                return false;

            if (*at != '}')
                return false;

            if (id_len == 1)
            {
                switch (*id)
                {
                case '*': {
                    char end = at[1];
                    *(const char**)output = line;
                    NEXT_FIELD(sizeof(char*));
                    int size = 0;
                    while (*line != end && *line != '\n')
                    {
                        size++;
                        line++;
                    }
                    *(int*)output = size;
                    NEXT_FIELD(sizeof(int));
                } break;
                case 'd': {
                    if (*line >= '0' && *line <= '9' || (line[0] == '-' && line[1] >= '0' && line[1] <= '9'))
                    {
                        *(int64_t*)output = ctx->rc_parse_int64(&line);
                        NEXT_FIELD(sizeof(int64_t));
                    }
                    else
                        return false;
                } break;
                case 'x': {
                    if (*line >= '0' && *line <= '9' || *line >= 'a' && *line <= 'f' || *line >= 'A' && *line <= 'F')
                    {
                        *(uint64_t*)output = ctx->rc_parse_uint64_hex(&line);
                        NEXT_FIELD(sizeof(uint64_t));
                    }
                    else
                        return false;
                } break;
                case 'f': {
                    if (*line >= '0' && *line <= '9')
                    {
                        *(double*)output = ctx->rc_parse_float64(&line);
                        NEXT_FIELD(sizeof(double));
                    }
                    else
                        return false;
                } break;
                default:
                    return false;
                }
            }
            else if (strncmp(id, "id", id_len) == 0)
            {
                if (*line >= 'a' && *line <= 'z' || *line >= 'A' && *line <= 'Z' || *line == '_')
                {
                    *(const char**)output = line;
                    NEXT_FIELD(sizeof(const char*));

                    *(int*)output = ctx->rc_parse_identifier(&line);
                    NEXT_FIELD(sizeof(int));
                }
                else
                    return false;
            }
            else
            {
                bool found = false;
                for (int i = 0; i < MAX_USER_TYPES; ++i)
                {
                    if (strncmp(id, ctx->user_types[i].typename, strlen(ctx->user_types[i].typename)) == 0)
                    {
                        found = true;
                        ctx->user_types[i].match_struct_func(ctx, &line, output);
                        break;
                    }
                }
                if (!found)
                    return false;
            }
        } break;
        default: {
            if (*line != c)
                return false;
            line++;
        } break;
        }
    }

    *in_line = line;
    return true;
}

bool
runc_vmatch(Runc_Ctx* ctx, const char** in_line, char* pattern, va_list* args)
{
    const char* line = *in_line;

    for(char* at = pattern; *at; ++at)
    {
        char c = *at;
        switch(c)
        {
            case ' ': case '\t': case '\r': {
                if(!is_whitespace(*line))
                    return false;
                while(is_whitespace(*line)) 
                    line++;
            } break;
            case '{': {
                at++;
                const char* id = at;

                int id_len = (*at == '*') ? at++, 1 : ctx->rc_parse_identifier((const char**)&at);
                if(id_len <= 0)
                    return false;

                if(*at != '}')
                    return false;

                if(id_len == 1)
                {
                    switch(*id)
                    {
                        case '*': {
                            char end = at[1];
                            *va_arg(*args, const char**) = line;
                            int size = 0;
                            while(*line != end && *line != '\n')
                            {
                                size++;
                                line++;
                            }
                            *va_arg(*args, int*) = size;
                        } break;
                        case 'd': {
                            if(*line >= '0' && *line <= '9' || (line[0] == '-' && line[1] >= '0' && line[1] <= '9'))
                            {
                                int64_t* iarg = va_arg(*args, int64_t*);
                                *iarg = ctx->rc_parse_int64(&line);
                            }
                            else
                                return false;
                        } break;
                        case 'x': {
                            if(*line >= '0' && *line <= '9' || *line >= 'a' && *line <= 'f' || *line >= 'A' && *line <= 'F')
                            {
                                uint64_t* uarg = va_arg(*args, uint64_t*);
                                *uarg = ctx->rc_parse_uint64_hex(&line);
                            }
                            else
                                return false;
                        } break;
                        case 'f': {
                            if(*line >= '0' && *line <= '9')
                            {
                                double* darg = va_arg(*args, double*);
                                *darg = ctx->rc_parse_float64(&line);
                            }
                            else
                                return false;
                        } break;
                        default: 
                            return false;
                    }
                }
                else if(strncmp(id, "id", id_len) == 0)
                {
                    if(*line >= 'a' && *line <= 'z' || *line >= 'A' && *line <= 'Z' || *line == '_')
                    {
                        const char** substline = va_arg(*args, const char**);
                        *substline = line;
                        int* toint = va_arg(*args, int*);
                        *toint = ctx->rc_parse_identifier(&line);
                    }
                    else
                        return false;
                }
                else
                {
                    bool found = false;
                    for(int i = 0; i < MAX_USER_TYPES; ++i)
                    {
                        if(strncmp(id, ctx->user_types[i].typename, strlen(ctx->user_types[i].typename)) == 0)
                        {
                            found = true;
                            ctx->user_types[i].match_func(ctx, &line, args);
                            break;
                        }
                    }
                    if(!found)
                        return false;
                }
            } break;
            default: {
                if(*line != c)
                    return false;
                line++;
            } break;
        }
    }

    *in_line = line;
    return true;
}

bool
runc_match(Runc_Ctx* ctx, const char** in_line, char* pattern, ...)
{
    va_list args;
    va_start(args, pattern); 
    bool res = runc_vmatch(ctx, in_line, pattern, &args);
    va_end(args);
    return res;
}

void
runc_clean_dir()
{
    Nob_File_Paths paths = {0};
    if(nob_read_entire_dir(".", &paths))
    {
        for(size_t i = 0; i < paths.count; ++i)
        {
            char* extension = nob_temp_file_ext(paths.items[i]);
            if(strcmp(extension, ".exp") == 0 
            || strcmp(extension, ".ilk") == 0
            || strcmp(extension, ".pdb") == 0
            || strcmp(extension, ".lib") == 0
            || strcmp(extension, ".out") == 0
            || strcmp(extension, ".obj") == 0)
            {
                remove(paths.items[i]);
            }
        }
    }
}

void
runc_init_helper_api(Runc_Ctx* ctx)
{
    ctx->rc_parse_int64 = hpa_parse_int64;
    ctx->rc_parse_int32 = hpa_parse_int32;
    ctx->rc_parse_int16 = hpa_parse_int16;
    ctx->rc_parse_int8 = hpa_parse_int8;
    ctx->rc_parse_int64_length = hpa_parse_int64_length;
    ctx->rc_parse_int32_length = hpa_parse_int32_length;
    ctx->rc_parse_int16_length = hpa_parse_int16_length;
    ctx->rc_parse_int8_length = hpa_parse_int8_length;
    ctx->rc_parse_uint64 = hpa_parse_uint64;
    ctx->rc_parse_uint32 = hpa_parse_uint32;
    ctx->rc_parse_uint16 = hpa_parse_uint16;
    ctx->rc_parse_uint8 = hpa_parse_uint8;
    ctx->rc_parse_uint64_length = hpa_parse_uint64_length;
    ctx->rc_parse_uint32_length = hpa_parse_uint32_length;
    ctx->rc_parse_uint16_length = hpa_parse_uint16_length;
    ctx->rc_parse_uint8_length = hpa_parse_uint8_length;
    ctx->rc_parse_uint64_hex = hpa_parse_uint64_hex;
    ctx->rc_parse_uint64_prefixed_hex = hpa_parse_uint64_prefixed_hex;
    ctx->rc_parse_uint64_hex_length = hpa_parse_uint64_hex_length;
    ctx->rc_parse_uint64_prefixed_hex_length = hpa_parse_uint64_prefixed_hex_length;
    ctx->rc_parse_uint64_oct = hpa_parse_uint64_oct;
    ctx->rc_parse_uint64_oct_length = hpa_parse_uint64_oct_length;
    ctx->rc_parse_uint64_bin = hpa_parse_uint64_bin;
    ctx->rc_parse_uint64_bin_length = hpa_parse_uint64_bin_length;
    ctx->rc_parse_float64 = hpa_parse_float64;
    ctx->rc_parse_float32 = hpa_parse_float32;
    ctx->rc_parse_float64_length = hpa_parse_float64_length;
    ctx->rc_parse_float32_length = hpa_parse_float32_length;
    ctx->rc_parse_identifier = hpa_parse_identifier;
    ctx->rc_parse_identifier_length = hpa_parse_identifier_length;
    ctx->rc_parse_escape_sequence = hpa_parse_escape_sequence;
    ctx->rc_parse_whitespace = hpa_parse_whitespace;
    ctx->rc_parse_until_eol = hpa_parse_until_eol;
    ctx->rc_parse_until_eol_length = hpa_parse_until_eol_length;
    ctx->rc_parse_until_char = hpa_parse_until_char;
    ctx->rc_parse_until_char_length = hpa_parse_until_char_length;
    ctx->rc_parse_keyword = hpa_parse_keyword;
    ctx->rc_parse_keyword_length = hpa_parse_keyword_length;
    ctx->rc_parse_char = rc_parse_char;

    ctx->rc_match = runc_match;
    ctx->rc_vmatch = runc_vmatch;
    ctx->rc_match_struct = runc_match_struct;
    ctx->rc_clean_dir = runc_clean_dir;
}

static void* runc_scratch_data;

uint64_t
runc_file_size(FILE* file)
{
    #ifdef _WIN32
    _fseeki64(file, 0, SEEK_END);
    uint64_t size_bytes = _ftelli64(file);
    _fseeki64(file, 0, SEEK_SET);
    #else
    fseek(file, 0, SEEK_END);
    uint64_t size_bytes = ftell(file);
    fseek(file, 0, SEEK_SET);
    #endif
    return size_bytes;
}

void
runc_process_file(Runc_Ctx* ctx, runc_command_t* cmd)
{
    assert(ctx->input && "input and output file must be set");

    FILE* input = ctx->input;
    uint64_t index = 0;
    while(!feof(input))
    {
        char* line = fgets(runc_scratch_data, ctx->input_size_bytes, input);
        if(!line)
            break;

        cmd(ctx, line, index);
        index++;
    }
}

const char*
runc_os_error()
{
#if _WIN32
    return nob_win32_error_message(GetLastError());
#else
    return strerror(errno);
#endif
}

void*
runc_os_procaddress(void* handle, const char* name)
{
#ifdef _WIN32
    return GetProcAddress(handle, name);
#else
    return dlsym(handle, name);
#endif
}

int
main(int argc, char** argv)
{
    if(argc <= 2)
    {
        printf("usage: %s <input_file> <commands.c>\n", argv[0]);
        return 0;
    }

#ifdef _WIN32
    char exepath[MAX_PATH];
    GetModuleFileNameA(NULL, exepath, MAX_PATH);
#else
    char exepath[PATH_MAX];
    readlink("/proc/self/exe", exepath, PATH_MAX);
#endif

    char* runc_path = nob_temp_dir_name(exepath);
    char* name = nob_temp_file_name(argv[2]);
    char* ext = nob_temp_file_ext(argv[2]);
    if(ext)
        name[strlen(name) - strlen(ext)] = 0;

    nob_minimal_log_level = NOB_ERROR;

    FILE* input = 0;
    if(strcmp(argv[1], "stdin") == 0)
        input = stdin;
    else
        input = fopen(argv[1], "rb");
    if(!input)
    {
        nob_log(NOB_ERROR, "Could not open input file '%s' for read. Error: %s", argv[1], runc_os_error());
        return 1;
    }

    Nob_Cmd cmd = {0};
#if USE_CLANG
    nob_cmd_append(&cmd, "clang", "-shared", "-fPIC");
    nob_cmd_append(&cmd, argv[2]);
    nob_cmd_append(&cmd, nob_temp_sprintf("-I%s/../src", runc_path));
    nob_cmd_append(&cmd, "-o", nob_temp_sprintf("%s.dll", name));
    #ifdef __linux__
    nob_cmd_append(&cmd, "-ldl");
    #endif
#else
    nob_cmd_append(&cmd, "cl", "/nologo");
    //nob_cmd_append(&cmd, "/Zi");
    nob_cmd_append(&cmd, argv[2]);
    nob_cmd_append(&cmd, nob_temp_sprintf("/I%s/../src", runc_path));
    nob_cmd_append(&cmd, "/link", "/DLL");
    nob_cmd_append(&cmd, nob_temp_sprintf("/OUT:%s.dll", name));
#endif

    char buffer[256] = {0};
    sprintf(buffer, "%s.out", name);
    if (!nob_cmd_run(&cmd, .stdout_path = buffer))
        return 1;

    
    #ifdef _WIN32
    HMODULE lib = LoadLibraryA(nob_temp_sprintf("%s.dll", name));
    #else
    void* lib = dlopen(nob_temp_sprintf("./%s.dll", name), RTLD_LAZY);
    #endif
    
    if(!lib)
    {
        nob_log(NOB_ERROR, "Could not open library %s. Error: %s", nob_temp_sprintf("%s.dll", name), dlerror());
        return 1;
    }

    i_runc_initialize = (runc_initialize_t*)runc_os_procaddress(lib, "runc_initialize");
    i_runc_finalize = (runc_finalize_t*)runc_os_procaddress(lib, "runc_finalize");
    i_runc_command = (runc_command_t*)runc_os_procaddress(lib, "runc_command");
    
    if(!i_runc_command)
    {
        nob_log(NOB_ERROR, "Could not find API runc_command on '%s'.", argv[2]);
        return 1;
    }

    // NOTE(psv): When getting data from stdin it is not immediately, 
    // so yeah, we need to wait here.
    if(input == stdin)
    {
        while(runc_file_size(input) == 0)
        #ifdef _WIN32
            Sleep(10);
        #else
            usleep(10000);
        #endif
    }

    Runc_Ctx ctx = { 
        .input = input, 
        .input_size_bytes = runc_file_size(input),
    };

    runc_scratch_data = calloc(1, ctx.input_size_bytes + 1);
    runc_init_helper_api(&ctx);

    if(i_runc_initialize)
        i_runc_initialize(&ctx);

    runc_process_file(&ctx, i_runc_command);

    if(i_runc_finalize)
        i_runc_finalize(&ctx);

    return 0;
}
