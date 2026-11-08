#include "collector_tail.h"

#include <sys/stat.h>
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

int collector_tail_recover(FILE **stream, const char *path) {
    struct stat fd_st;
    struct stat path_st;

    if (stream == NULL || *stream == NULL || path == NULL)
        return 0;

    if (fstat(fileno(*stream), &fd_st) != 0)
        return 0;

    if (stat(path, &path_st) != 0)
        return 0; /* chemin momentanement absent : on retentera plus tard */

    long pos = ftell(*stream);
    int truncated_in_place = pos >= 0 && (long long)pos > fd_st.st_size;
    int recreated = path_st.st_ino != fd_st.st_ino;

    if (!truncated_in_place && !recreated)
        return 0; /* rien d'anormal : juste pas de nouvelle ligne pour l'instant */

    FILE *reopened = fopen(path, "r");
    if (reopened == NULL)
        return 0; /* echec passager : on retentera plus tard, flux laisse tel quel */

    fclose(*stream);
    *stream = reopened;
    return 1;
}
