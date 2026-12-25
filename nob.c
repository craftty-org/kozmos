#define FS_IMPLEMENTATION
#include "thirdparty/fs.h"

#define NOB_IMPLEMENTATION

#include "nob.h"


#include <string.h>

#define BUILD_FOLDER    "build/"
#define SRC_FOLDER      "src/"

#define CC              "safecc"
#define CC_FLAGS        "-Wall", "-Wextra", "-O2", "-fsafe-c-bounds=proven"
#define LIBS            "-lncursesw"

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

    nob_cmd_append(&cmd, CC, CC_FLAGS, "-o", BUILD_FOLDER"kozmos", SRC_FOLDER"main.c", LIBS);

    if (!nob_cmd_run(&cmd)) {
        return 1;
    }

    return 0;
}
