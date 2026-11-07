/* Exec hook, loaded in every dynamically-linked process of the poste via
 * /etc/ld.so.preload (see Dockerfile). Reports two things to the host agent
 * over a Unix datagram socket, the instant they happen:
 *   - every exec (constructor, below);
 *   - every connect() call (wrapper, below) — polling /proc/net/tcp
 *     afterwards can miss a refused connection (nothing listens: a
 *     lateral-movement probe) or one too short-lived to still show up at
 *     the next poll (a sub-second C2 beat). See contracts/lab.md.
 * Must never disturb the process it runs in: no stdout/stderr, no heap
 * allocation, and any failure (agent not running, socket busy, ...) is
 * silently ignored; connect()'s real result and errno are never altered.
 */
#define _GNU_SOURCE /* RTLD_NEXT */

#include "exec_hook_format.h"

#include <arpa/inet.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#define EXEC_HOOK_SOCKET_PATH "/run/poste-agent/exec.sock"
#define EXEC_HOOK_CMDLINE_MAX 4096
#define EXEC_HOOK_DATAGRAM_MAX 4096

/* Best-effort send to the agent: failures (agent not running, socket
 * busy...) are silently ignored, the caller's errno/result are its own to
 * preserve. */
static void send_to_agent(const char *datagram, size_t length) {
    int sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock < 0) {
        return;
    }

    struct sockaddr_un address;
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    (void)snprintf(address.sun_path, sizeof(address.sun_path), "%s", EXEC_HOOK_SOCKET_PATH);

    (void)sendto(sock, datagram, length, MSG_DONTWAIT, (struct sockaddr *)&address,
                 sizeof(address));
    close(sock);
}

static size_t read_cmdline(char *buffer, size_t buffer_size) {
    int fd = open("/proc/self/cmdline", O_RDONLY);
    if (fd < 0) {
        return 0;
    }

    ssize_t got = read(fd, buffer, buffer_size - 1);
    close(fd);
    if (got < 0) {
        return 0;
    }

    /* /proc/self/cmdline is argv, NUL-separated: turn it into one readable
     * line, matching what the polling agent already produces. */
    for (ssize_t i = 0; i < got; i++) {
        if (buffer[i] == '\0') {
            buffer[i] = ' ';
        }
    }
    while (got > 0 && buffer[got - 1] == ' ') {
        got--; /* drop the trailing separator-turned-space */
    }
    buffer[got] = '\0';
    return (size_t)got;
}

__attribute__((constructor)) static void exec_hook_report(void) {
    int saved_errno = errno;

    char cmdline[EXEC_HOOK_CMDLINE_MAX];
    if (read_cmdline(cmdline, sizeof(cmdline)) == 0) {
        errno = saved_errno;
        return;
    }

    char exe[PATH_MAX];
    ssize_t exe_length = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (exe_length < 0) {
        errno = saved_errno;
        return;
    }
    exe[exe_length] = '\0';

    char datagram[EXEC_HOOK_DATAGRAM_MAX];
    size_t datagram_length =
        exec_hook_format_datagram(datagram, sizeof(datagram), (long)getpid(), (long)getppid(),
                                  (long)getuid(), exe, cmdline);
    if (datagram_length != (size_t)-1) {
        send_to_agent(datagram, datagram_length);
    }

    errno = saved_errno;
}

typedef int (*connect_fn)(int, const struct sockaddr *, socklen_t);
static connect_fn real_connect = NULL;

/* Wraps libc's connect(): calls the real one unconditionally, reports the
 * attempt to the agent on the way out, and restores errno so the caller
 * never sees a difference. Only AF_INET (the lab is IPv4-only) is reported;
 * anything else is passed through untouched. */
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    if (real_connect == NULL) {
        real_connect = (connect_fn)dlsym(RTLD_NEXT, "connect");
    }
    if (real_connect == NULL) {
        errno = ENOSYS;
        return -1;
    }

    int result = real_connect(sockfd, addr, addrlen);
    int saved_errno = errno;

    if (addr != NULL && addr->sa_family == AF_INET && addrlen >= sizeof(struct sockaddr_in)) {
        const struct sockaddr_in *inet_addr = (const struct sockaddr_in *)addr;
        char dest_ip[INET_ADDRSTRLEN];
        if (inet_ntop(AF_INET, &inet_addr->sin_addr, dest_ip, sizeof(dest_ip)) != NULL) {
            int socket_type = 0;
            socklen_t type_length = sizeof(socket_type);
            const char *proto = "tcp";
            if (getsockopt(sockfd, SOL_SOCKET, SO_TYPE, &socket_type, &type_length) == 0 &&
                socket_type == SOCK_DGRAM) {
                proto = "udp";
            }

            char exe[PATH_MAX];
            ssize_t exe_length = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
            const char *proc_name = "?";
            if (exe_length > 0) {
                exe[exe_length] = '\0';
                const char *slash = strrchr(exe, '/');
                proc_name = (slash != NULL) ? slash + 1 : exe;
            }

            char datagram[EXEC_HOOK_DATAGRAM_MAX];
            size_t datagram_length = conn_hook_format_datagram(
                datagram, sizeof(datagram), (long)getpid(), proc_name, dest_ip,
                (long)ntohs(inet_addr->sin_port), proto);
            if (datagram_length != (size_t)-1) {
                send_to_agent(datagram, datagram_length);
            }
        }
    }

    errno = saved_errno;
    return result;
}
