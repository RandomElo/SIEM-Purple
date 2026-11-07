#include "exec_hook_format.h"

#include <stdio.h>
#include <string.h>

/* Appends one decimal number followed by a NUL separator. Fails (whole
 * datagram is abandoned) if it does not fit: these are the small fixed
 * fields, never worth truncating. */
static int append_long_field(char *buffer, size_t buffer_size, size_t *offset, long value) {
    int written = snprintf(buffer + *offset, buffer_size - *offset, "%ld", value);
    if (written < 0 || (size_t)written >= buffer_size - *offset) {
        return -1;
    }
    *offset += (size_t)written;

    if (*offset >= buffer_size) {
        return -1;
    }
    buffer[(*offset)++] = '\0';
    return 0;
}

/* Appends a string followed by a NUL separator. Same all-or-nothing rule as
 * append_long_field: `exe` is small and fixed, truncating it would be
 * useless. */
static int append_string_field(char *buffer, size_t buffer_size, size_t *offset,
                               const char *value) {
    size_t length = strlen(value);
    if (length >= buffer_size - *offset) {
        return -1;
    }
    memcpy(buffer + *offset, value, length);
    *offset += length;
    buffer[(*offset)++] = '\0';
    return 0;
}

size_t exec_hook_format_datagram(char *buffer, size_t buffer_size, long pid, long ppid, long uid,
                                 const char *exe, const char *cmdline) {
    if (buffer == NULL || buffer_size == 0 || exe == NULL || cmdline == NULL) {
        return (size_t)-1;
    }

    size_t offset = 0;
    if (append_string_field(buffer, buffer_size, &offset, "exec") != 0 ||
        append_long_field(buffer, buffer_size, &offset, pid) != 0 ||
        append_long_field(buffer, buffer_size, &offset, ppid) != 0 ||
        append_long_field(buffer, buffer_size, &offset, uid) != 0 ||
        append_string_field(buffer, buffer_size, &offset, exe) != 0) {
        return (size_t)-1;
    }

    /* cmdline is last and has no trailing separator: truncate it instead of
     * failing the whole datagram if it does not fit. */
    size_t remaining = buffer_size - offset;
    size_t cmdline_length = strlen(cmdline);
    if (cmdline_length > remaining) {
        cmdline_length = remaining;
    }
    memcpy(buffer + offset, cmdline, cmdline_length);
    offset += cmdline_length;

    return offset;
}

size_t conn_hook_format_datagram(char *buffer, size_t buffer_size, long pid, const char *proc,
                                 const char *dest_ip, long dest_port, const char *proto) {
    if (buffer == NULL || buffer_size == 0 || proc == NULL || dest_ip == NULL ||
        proto == NULL) {
        return (size_t)-1;
    }

    size_t offset = 0;
    if (append_string_field(buffer, buffer_size, &offset, "conn") != 0 ||
        append_long_field(buffer, buffer_size, &offset, pid) != 0 ||
        append_string_field(buffer, buffer_size, &offset, proc) != 0 ||
        append_string_field(buffer, buffer_size, &offset, dest_ip) != 0 ||
        append_long_field(buffer, buffer_size, &offset, dest_port) != 0) {
        return (size_t)-1;
    }

    /* proto is last and has no trailing separator: truncate it instead of
     * failing the whole datagram if it does not fit (it never should, it is
     * always "tcp" or "udp", but the rule matches exec_hook_format_datagram). */
    size_t remaining = buffer_size - offset;
    size_t proto_length = strlen(proto);
    if (proto_length > remaining) {
        proto_length = remaining;
    }
    memcpy(buffer + offset, proto, proto_length);
    offset += proto_length;

    return offset;
}
