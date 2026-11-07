/* Implements siem/collector.h by starting/stopping every collector this
 * module has: agent.jsonl (poste), auth.log (ssh), access.log (web) and the
 * two network sensors' SYN logs (ssh, web; see lab/sensor/ and
 * contracts/lab.md). Each one runs its own tailing thread; see their
 * CLAUDE.md for why (not the single-epoll-loop design the module doc
 * describes). */
#include <stddef.h>

#include <siem/collector.h>

#include "collector_access_log.h"
#include "collector_agent_json.h"
#include "collector_auth_log.h"
#include "collector_network_log.h"

#define COLLECTOR_NETWORK_SSH_LOG "/var/log/lab/net/cible-ssh.log"
#define COLLECTOR_NETWORK_WEB_LOG "/var/log/lab/net/cible-web.log"

static collector_network_log_handle_t *network_ssh_handle;
static collector_network_log_handle_t *network_web_handle;

int collector_start_all(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx) {
    if (collector_agent_start(on_event, on_reject, ctx) != 0) {
        return -1;
    }

    if (collector_auth_start(on_event, on_reject, ctx) != 0) {
        collector_agent_stop();
        return -1;
    }

    if (collector_access_start(on_event, on_reject, ctx) != 0) {
        collector_auth_stop();
        collector_agent_stop();
        return -1;
    }

    /* The network sensors are their own containers (lab/sensor/): if either
     * log never appears (sensor not deployed for that target), this
     * collector just waits for it rather than failing the whole SIEM
     * (collector_tail_open retries). */
    network_ssh_handle =
        collector_network_log_start(COLLECTOR_NETWORK_SSH_LOG, on_event, on_reject, ctx);
    network_web_handle =
        collector_network_log_start(COLLECTOR_NETWORK_WEB_LOG, on_event, on_reject, ctx);

    return 0;
}

void collector_stop_all(void) {
    collector_network_log_stop(network_ssh_handle);
    collector_network_log_stop(network_web_handle);
    network_ssh_handle = NULL;
    network_web_handle = NULL;
    collector_access_stop();
    collector_auth_stop();
    collector_agent_stop();
}
