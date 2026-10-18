/* Main loop of the siem executable: storage, collectors, detection pipeline
 * and API server, wired together until a stop is requested. */
#ifndef SIEM_APP_RUN_H
#define SIEM_APP_RUN_H

#include <signal.h>

#include "app_config.h"

/* Runs until *stop becomes non-zero (set by a signal handler), then stops the
 * collectors and releases everything. Returns 0 after a clean stop, negative
 * when a component fails to start. */
int app_run(const app_config_t *config, volatile sig_atomic_t *stop);

#endif /* SIEM_APP_RUN_H */
