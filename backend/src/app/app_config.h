/* Runtime configuration of the siem executable, read from the environment. */
#ifndef SIEM_APP_CONFIG_H
#define SIEM_APP_CONFIG_H

#include <stddef.h>

#define APP_CONFIG_VALUE_MAX 256
#define APP_RUNS_DIR_DEFAULT "/var/lib/siem/runs"
#define APP_API_PORT_DEFAULT 8080
#define APP_RULES_DIR_DEFAULT "/etc/siem/rules"

typedef struct {
    char dsn[APP_CONFIG_VALUE_MAX];       /* SIEM_DB_DSN, empty by default */
    char runs_dir[APP_CONFIG_VALUE_MAX];  /* SIEM_RUNS_DIR, see contracts/lab.md */
    int api_port;                         /* SIEM_API_PORT, see contracts/api.md */
    char rules_dir[APP_CONFIG_VALUE_MAX]; /* SIEM_RULES_DIR : regles de signature en
                                           * JSON (detection_load_rules), voir
                                           * backend/rules/ et backend/src/detection/CLAUDE.md */
} app_config_t;

/* Returns 0 on success, negative when a variable is invalid or too long. */
int app_config_from_env(app_config_t *out);

/* Writes to out the path of <runs_dir>/<date>/ground-truth.jsonl for the most
 * recent run (dates sort by name) that has one. Returns 0 on success,
 * negative when there is none or out is too small. */
int app_find_latest_ground_truth(const char *runs_dir, char *out, size_t out_size);

#endif /* SIEM_APP_CONFIG_H */
