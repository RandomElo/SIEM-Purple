#ifndef SIEM_COLLECTOR_TAIL_H
#define SIEM_COLLECTOR_TAIL_H

#include <stdio.h>

/* Opens `path` for reading, retrying every `poll_ms` while `*running` is
 * non-zero and the file does not exist yet (or is not readable). Returns the
 * open stream once it succeeds, or NULL once `*running` drops to 0 without
 * ever opening it. Lets a collector started before its source exists keep
 * waiting instead of giving up for good on the first failed `fopen`. */
FILE *collector_tail_open(const char *path, const volatile int *running, int poll_ms);

/* Call after a `fgets` that returned NULL (end of file for now). Detects two
 * ways a stream opened once and tailed forever gets stuck for good, and
 * recovers from both by reopening `path` and replacing `*stream`:
 *   - truncated in place (same inode, now smaller - `copytruncate`, or a
 *     plain `truncate`): the read position ends up past the new end;
 *   - deleted and recreated at the same path (a new inode): the open stream
 *     still points at the old, now-abandoned file, which nothing writes to
 *     any more, so it never reads another line even though `path` keeps
 *     growing. Seen for real on this project: a lab container restarting
 *     while the SIEM was already running and tailing its log.
 * Returns 1 if it reopened the stream, 0 if it left it alone (nothing wrong,
 * or `path` is momentarily missing - try again on the next poll). */
int collector_tail_recover(FILE **stream, const char *path);

#endif
