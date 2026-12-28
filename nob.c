#include <stdbool.h>
#include <stdio.h>
#define FS_IMPLEMENTATION
#include "thirdparty/fs.h"

#define NOB_IMPLEMENTATION

#include "nob.h"


#include <string.h>

#define BUILD_FOLDER    "build/"
#define SRC_FOLDER      "src/"

#define CC              "clang"
#define CC_FLAGS        "-Wall", "-Wextra", "-O2"
#define LIBS            "-lnotcurses-core", "-lnotcurses", "-lcurl"


static bool is_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}


static bool is_wanted(const Fs_Entry *e) {
    if (!is_file(e -> path) || strstr(e -> path, "/build/")) return false;

    char *name = fs_base_name(e -> path);
    bool match = name && strcmp(name + strlen(name) - 2, ".c") == 0;
    FS_FREE(name);
    return match;
}

int main(int argc, char **argv)
{
    // Hot-reloading for auto-build when nob.c is changed
    NOB_GO_REBUILD_URSELF(argc, argv);


    if (argc > 1 && strcmp(argv[1], "clean") == 0) {
        fs_remove_all(BUILD_FOLDER);
        nob_log(NOB_INFO, "Removed the build folder");
        return 0;
    }
    
    if (!nob_mkdir_if_not_exists(BUILD_FOLDER)) return 1;

    Nob_Cmd cmd = {0};

    nob_cmd_append(&cmd, CC, CC_FLAGS, "-o", BUILD_FOLDER"kozmos");

    Fs_Entries entries = {0};

    if (!fs_dir_entries(SRC_FOLDER, FS_SHALLOW, false, &entries)) {
        perror(SRC_FOLDER);
        return 1;
    }

    fs_foreach(e, &entries) {
        if (!is_wanted(e)) continue;
        nob_cmd_append(&cmd, e -> path);
    }

    nob_cmd_append(&cmd, LIBS);

    if (!nob_cmd_run(&cmd)) {
        return 1;
    }

    return 0;
}
