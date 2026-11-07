#ifndef EXEC_HOOK_FORMAT_H
#define EXEC_HOOK_FORMAT_H

#include <stddef.h>

/* Fills `buffer` with the exec hook's exec datagram:
 * "exec\0pid\0ppid\0uid\0exe\0cmdline" (six NUL-separated fields, no
 * trailing NUL beyond the last field). `cmdline` is truncated if the
 * buffer is too small to hold it in full, as long as the fixed fields
 * (the "exec" tag, pid, ppid, uid, exe) still fit.
 *
 * Returns the number of bytes written, or (size_t)-1 if even the fixed
 * fields do not fit in `buffer`. */
size_t exec_hook_format_datagram(char *buffer, size_t buffer_size, long pid, long ppid, long uid,
                                 const char *exe, const char *cmdline);

/* Fills `buffer` with the connect() wrapper's datagram:
 * "conn\0pid\0proc\0dest_ip\0dest_port\0proto" (six NUL-separated fields,
 * no trailing NUL beyond the last field). Reports a connection attempt the
 * instant connect() is called, so a refused or very short-lived connection
 * is never missed the way polling /proc/net/tcp afterwards can miss it
 * (contracts/lab.md). Same truncation rule: `proto` (the last field) is
 * truncated if needed, the rest is all-or-nothing.
 *
 * Returns the number of bytes written, or (size_t)-1 if even the fixed
 * fields do not fit in `buffer`. */
size_t conn_hook_format_datagram(char *buffer, size_t buffer_size, long pid, const char *proc,
                                 const char *dest_ip, long dest_port, const char *proto);

#endif
