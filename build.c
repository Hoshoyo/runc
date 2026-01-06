#define NOB_IMPLEMENTATION
#include "nob.h"
#include <stdbool.h>

#define SOURCE_PATH "../src"
#define INCLUDE_PATH ".."
#define OPTIMIZATION 0
#define USE_CLANG 1
#define DEBUG 0

void
search_path_for_source(const char* input_path, Nob_File_Paths* source_paths)
{
    Nob_File_Paths search_paths = {0};
    if(nob_read_entire_dir(input_path, &search_paths))
    {
        for (int i = 0; i < search_paths.count; ++i) 
        {
            Nob_String_Builder sb = {0};
            const char *path = search_paths.items[i];
            nob_sb_append_cstr(&sb, input_path);
            nob_sb_append_cstr(&sb, path);
            nob_sb_append_null(&sb);

            Nob_File_Type file_type = nob_get_file_type(sb.items);
            if(file_type == NOB_FILE_REGULAR)
            {
                nob_da_append(source_paths, sb.items); 
            }
        }
    }
}

bool
runc_needs_rebuild()
{
    Nob_File_Paths runc_source_paths = {0};
    search_path_for_source(SOURCE_PATH"/", &runc_source_paths);
    return nob_needs_rebuild("runc.exe", runc_source_paths.items, runc_source_paths.count);
}

void
debug_flags(Nob_Cmd* cmd)
{
    #ifdef _WIN32
    nob_cmd_append(cmd, "/Zi");
    #else
    nob_cmd_append(cmd, "-g");
    #endif
}

int
build_runc()
{
    Nob_Cmd cmd = {0};
#if USE_CLANG
    nob_cmd_append(&cmd, "clang");
#else
    nob_cmd_append(&cmd, "cl", "/nologo");
#endif

#if DEBUG
    debug_flags(&cmd);
#endif
#if OPTIMIZATION
    nob_cmd_append(&cmd, "-O2");
#endif

    // Source
    nob_cmd_append(&cmd, SOURCE_PATH"/runc.c");
    nob_cmd_append(&cmd, "-I"INCLUDE_PATH);
    nob_cc_output(&cmd, "runc.exe");
    
    if (!nob_cmd_run(&cmd, 0))
        return 1;

    return 0;
}

#ifdef __linux__
#define _chdir chdir
#endif

int main(int argc, char **argv)
{
    NOB_GO_REBUILD_URSELF(argc, argv);
    
    if(!nob_mkdir_if_not_exists("bin"))
        return 1;

    // Do build
    _chdir("bin");

    if(runc_needs_rebuild())
    {
        printf("Building runc...\n");
        if(build_runc() == 1)
            return 1;
    }

    _chdir("..");
    
    return 0;
}