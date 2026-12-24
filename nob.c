#define NOB_IMPLEMENTATION

#include "nob.h"

#define BUILD_FOLDER "build/"
#define SRC_FOLDER "src/"

int main(int argc, char **argv)
{
    // Hot-reloading for auto-build when nob.c is changed
    NOB_GO_REBUILD_URSELF(argc, argv);

    if (!nob_mkdir_if_not_exists(BUILD_FOLDER)) return 1;

    Nob_Cmd cmd = {0};

    nob_cmd_append(&cmd, "clang", "-Wall", "-Wextra", "-O2", "-o", BUILD_FOLDER"kozmos", SRC_FOLDER"main.c");

    if (!nob_cmd_run(&cmd)) return 1;

    return 0;
}
