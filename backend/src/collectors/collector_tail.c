#include "collector_tail.h"

#include <unistd.h>

FILE *collector_tail_open(const char *path, const volatile int *running, int poll_ms) {
    FILE *input;

    for (;;) {
        input = fopen(path, "r");
        if (input != NULL) {
            return input;
        }

        if (*running == 0) {
            return NULL;
        }

        usleep((unsigned int)poll_ms * 1000);
    }
}
