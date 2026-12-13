#include "forest_progress.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    assert(argc == 3);
    ForestProgress progress = {0};
    if (!strcmp(argv[1], "write")) {
        assert(!forest_progress_load(argv[2], &progress));
        forest_progress_record(&progress, false, 7, 3);
        assert(forest_progress_store(argv[2], &progress));
        forest_progress_record(&progress, true, 19, 6);
        assert(forest_progress_store(argv[2], &progress));
    } else {
        assert(forest_progress_load(argv[2], &progress));
        if (!strcmp(argv[1], "read")) {
            assert(progress.runs == 2 && progress.clears == 1 && progress.kills == 26 && progress.best_level == 6);
        } else {
            assert(progress.runs == 1 && progress.clears == 0 && progress.kills == 7 && progress.best_level == 3);
        }
    }
    return 0;
}
