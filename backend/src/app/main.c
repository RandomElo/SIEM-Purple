/* Entry point. Placeholder until the modules exist: it will open storage,
 * start collectors, feed detection and serve the API (see CLAUDE.md). */
/*#include <stdio.h>

int main(void) {
    puts("siem-purple: no module wired yet");
    return 0;
}*/

#include "app_run.h"

#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop_requested;

static void handle_signal(int signal_number) {
    (void)signal_number;
    stop_requested = 1;
}

int main(void) {
    app_config_t config;

    if (app_config_from_env(&config) != 0) {
        fputs("siem-purple: invalid configuration\n", stderr);
        return 1;
    }

    if (signal(SIGINT, handle_signal) == SIG_ERR ||
        signal(SIGTERM, handle_signal) == SIG_ERR) {
        fputs("siem-purple: cannot install signal handlers\n", stderr);
        return 1;
    }

    if (app_run(&config, &stop_requested) != 0) {
        fputs("siem-purple: failed to start\n", stderr);
        return 1;
    }

    return 0;
}