#ifndef SIEM_COLLECTOR_TAIL_H
#define SIEM_COLLECTOR_TAIL_H

#include <stdio.h>

/* Opens `path` for reading, retrying every `poll_ms` while `*running` is
 * non-zero and the file does not exist yet (or is not readable). Returns the
 * open stream once it succeeds, or NULL once `*running` drops to 0 without
 * ever opening it. Lets a collector started before its source exists keep
 * waiting instead of giving up for good on the first failed `fopen`. */
FILE *collector_tail_open(const char *path, const volatile int *running, int poll_ms);

#endif
