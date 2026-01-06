#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

typedef struct Runc_Ctx Runc_Ctx;

#define MAX_USER_TYPES 64
typedef void runc_new_type_t(Runc_Ctx*,const char**, va_list*);
typedef void runc_new_struct_type_t(Runc_Ctx*,const char**, void*);

typedef struct {
    runc_new_type_t*        match_func;
    runc_new_struct_type_t* match_struct_func;
    const char*             typename;
} Runc_UserType;

struct Runc_Ctx {
    // Data owned by the user
    void* extra_data;
    uint64_t data_size;
    Runc_UserType user_types[MAX_USER_TYPES];

    // Data owned by runc
    FILE*    input;
    uint64_t input_size_bytes;
    FILE*    output;

    // Runc helper API
    int64_t  (*rc_parse_int64)(const char** stream);
    int32_t  (*rc_parse_int32)(const char** stream);
    int16_t  (*rc_parse_int16)(const char** stream);
    int8_t   (*rc_parse_int8)(const char** stream);
    int64_t  (*rc_parse_int64_length)(const char** stream, int length);
    int32_t  (*rc_parse_int32_length)(const char** stream, int length);
    int16_t  (*rc_parse_int16_length)(const char** stream, int length);
    int8_t   (*rc_parse_int8_length)(const char** stream, int length);
    uint64_t (*rc_parse_uint64)(const char** stream);
    uint32_t (*rc_parse_uint32)(const char** stream);
    uint16_t (*rc_parse_uint16)(const char** stream);
    uint8_t  (*rc_parse_uint8)(const char** stream);
    uint64_t (*rc_parse_uint64_length)(const char** stream, int length);
    uint32_t (*rc_parse_uint32_length)(const char** stream, int length);
    uint16_t (*rc_parse_uint16_length)(const char** stream, int length);
    uint8_t  (*rc_parse_uint8_length)(const char** stream, int length);
    uint64_t (*rc_parse_uint64_hex)(const char** stream);
    uint64_t (*rc_parse_uint64_prefixed_hex)(const char** stream);
    uint64_t (*rc_parse_uint64_hex_length)(const char** stream, int length);
    uint64_t (*rc_parse_uint64_prefixed_hex_length)(const char** stream, int length);
    uint64_t (*rc_parse_uint64_oct)(const char** stream);
    uint64_t (*rc_parse_uint64_oct_length)(const char** stream, int length);
    uint64_t (*rc_parse_uint64_bin)(const char** stream);
    uint64_t (*rc_parse_uint64_bin_length)(const char** stream, int length);
    double   (*rc_parse_float64)(const char** stream);
    float    (*rc_parse_float32)(const char** stream);
    double   (*rc_parse_float64_length)(const char** stream, int length);
    float    (*rc_parse_float32_length)(const char** stream, int length);
    int      (*rc_parse_identifier)(const char** stream);
    int      (*rc_parse_identifier_length)(const char** stream, int length);
    int      (*rc_parse_escape_sequence)(const char** stream, uint32_t* unicode);
    int      (*rc_parse_whitespace)(const char** stream);
    int      (*rc_parse_until_eol)(const char** stream);
    int      (*rc_parse_until_eol_length)(const char** stream, int length);
    int      (*rc_parse_until_char)(const char** stream, char c);
    int      (*rc_parse_until_char_length)(const char** stream, int length, char c);
    int      (*rc_parse_keyword)(const char** stream, const char* keyword);
    int      (*rc_parse_keyword_length)(const char** stream, int length, const char* keyword);
    char     (*rc_parse_char)(const char** stream);

    bool     (*rc_match)(Runc_Ctx* ctx, const char** line, char* pattern, ...);
    bool     (*rc_vmatch)(Runc_Ctx* ctx, const char** line, char* pattern, va_list* args);
    bool     (*rc_match_struct)(Runc_Ctx* ctx, const char** line, char* pattern, void* output);
    void     (*rc_clean_dir)();
};

#ifndef RUNC_API
#ifdef _WIN32
#ifdef __cplusplus
#define RUNC_API extern "C" __declspec(dllexport)
#else
#define RUNC_API __declspec(dllexport)
#endif
#else
#define RUNC_API
#endif
#endif

RUNC_API void runc_initialize(Runc_Ctx* user);
RUNC_API void runc_finalize(Runc_Ctx* user);
RUNC_API void runc_command(Runc_Ctx* ctx, const char* line, uint64_t index);