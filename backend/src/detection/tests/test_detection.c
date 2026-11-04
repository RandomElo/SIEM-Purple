/* Tests du moteur de detection (domaine B. Coeur).
 * Regles : brute force SSH et port scan (fenetres glissantes).
 * Le temps vient de event->timestamp_ms, jamais de l'horloge.
 */
#include "unity.h"

#include <stdio.h>
#include <string.h>

#include "siem/detection.h"

/* --- Capture des alertes levees par le moteur --- */
#define MAX_CAPTURED 16
static alert_t captured[MAX_CAPTURED];
static size_t captured_count;

static detection_engine_t *eng;

static void on_alert(const alert_t *alert, void *ctx) {
    (void)ctx;
    if (captured_count < MAX_CAPTURED)
        captured[captured_count] = *alert;
    captured_count++;
}

/* Combien d'alertes d'une regle donnee ont ete levees. */
static int count_rule(const char *rule) {
    int n = 0;
    for (size_t i = 0; i < captured_count && i < MAX_CAPTURED; i++)
        if (strcmp(captured[i].rule, rule) == 0)
            n++;
    return n;
}

void setUp(void) {
    captured_count = 0;
    eng = detection_create(on_alert, NULL);
}

void tearDown(void) {
    detection_destroy(eng);
    eng = NULL;
}

/* --- Brute force SSH --- */

static event_t auth_fail(const char *ip, int64_t ts_ms, int64_t id) {
    event_t e = {0};
    e.id = id;
    e.timestamp_ms = ts_ms;
    e.source = SOURCE_AUTH;
    e.type = EVENT_AUTH_FAIL;
    strcpy(e.actor, ip);
    strcpy(e.target, "server01");
    e.severity = SEVERITY_INFO;
    strcpy(e.raw, "Failed password");
    strcpy(e.details_json, "{}");
    return e;
}

void test_bruteforce_raises_one_alert(void) {
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.5", 1000 + (int64_t)i * 1000, i + 1);
        TEST_ASSERT_EQUAL_INT(0, detection_process_event(eng, &e));
    }
    TEST_ASSERT_EQUAL_INT(1, count_rule("ssh_bruteforce"));
    TEST_ASSERT_EQUAL_INT(SEVERITY_HIGH, captured[0].severity);
    TEST_ASSERT_EQUAL_INT(5, (int)captured[0].event_count);
    TEST_ASSERT_EQUAL_INT64(1, captured[0].event_ids[0]);
    TEST_ASSERT_EQUAL_INT64(5, captured[0].event_ids[4]);
}

void test_below_threshold_no_alert(void) {
    for (int i = 0; i < 4; i++) {
        event_t e = auth_fail("203.0.113.5", 1000 + (int64_t)i * 1000, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

void test_slow_attempts_no_alert(void) {
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.5", (int64_t)i * 60000, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

void test_two_ips_counted_separately(void) {
    for (int i = 0; i < 4; i++) {
        event_t a = auth_fail("10.0.0.1", 1000 + (int64_t)i * 100, i + 1);
        event_t b = auth_fail("10.0.0.2", 1000 + (int64_t)i * 100, i + 100);
        detection_process_event(eng, &a);
        detection_process_event(eng, &b);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

/* --- Port scan --- */

/* Un sondage de port : meme IP, cible "host:port" variable. */
static event_t port_probe(const char *ip, const char *target, int64_t ts_ms, int64_t id) {
    event_t e = {0};
    e.id = id;
    e.timestamp_ms = ts_ms;
    e.source = SOURCE_NETWORK;
    e.type = EVENT_PORT_SCAN;
    strcpy(e.actor, ip);
    strcpy(e.target, target);
    e.severity = SEVERITY_INFO;
    strcpy(e.raw, "SYN probe");
    strcpy(e.details_json, "{}");
    return e;
}

/* 10 ports distincts depuis une IP en quelques s -> une alerte port_scan. */
void test_portscan_raises_one_alert(void) {
    for (int i = 0; i < 10; i++) {
        char target[64];
        snprintf(target, sizeof(target), "cible-ssh:%d", 20 + i);
        event_t e = port_probe("203.0.113.9", target, 1000 + (int64_t)i * 200, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(1, count_rule("port_scan"));
    for (size_t i = 0; i < captured_count; i++) {
        if (strcmp(captured[i].rule, "port_scan") == 0) {
            TEST_ASSERT_EQUAL_INT(SEVERITY_MEDIUM, captured[i].severity);
            TEST_ASSERT_EQUAL_INT(10, (int)captured[i].event_count);
        }
    }
}

/* Le meme port touche 10 fois -> 1 seule cible distincte, pas un scan. */
void test_same_port_repeated_no_alert(void) {
    for (int i = 0; i < 10; i++) {
        event_t e = port_probe("203.0.113.9", "cible-ssh:22", 1000 + (int64_t)i * 200, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, count_rule("port_scan"));
}

/* 10 ports distincts mais 1 par minute -> trop etales, pas d'alerte. */
void test_portscan_slow_no_alert(void) {
    for (int i = 0; i < 10; i++) {
        char target[64];
        snprintf(target, sizeof(target), "cible-ssh:%d", 20 + i);
        event_t e = port_probe("203.0.113.9", target, (int64_t)i * 60000, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, count_rule("port_scan"));
}

/* --- Correlation : scan PUIS brute force = chaine d'attaque --- */

/* 10 ports sondes puis 5 echecs d'auth, meme IP, rapproches -> une chaine. */
void test_scan_then_bruteforce_is_chained(void) {
    for (int i = 0; i < 10; i++) {
        char target[64];
        snprintf(target, sizeof(target), "cible-ssh:%d", 20 + i);
        event_t e = port_probe("203.0.113.9", target, 1000 + (int64_t)i * 200, i + 1);
        detection_process_event(eng, &e);
    }
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.9", 4000 + (int64_t)i * 500, 100 + i);
        detection_process_event(eng, &e);
    }

    TEST_ASSERT_EQUAL_INT(1, count_rule("port_scan"));
    TEST_ASSERT_EQUAL_INT(1, count_rule("ssh_bruteforce"));
    TEST_ASSERT_EQUAL_INT(1, count_rule("attack_chain"));

    for (size_t i = 0; i < captured_count; i++) {
        if (strcmp(captured[i].rule, "attack_chain") == 0) {
            TEST_ASSERT_EQUAL_INT(SEVERITY_HIGH, captured[i].severity);
            TEST_ASSERT_TRUE(captured[i].chain_id != 0);
            /* la chaine couvre les deux phases (scan + brute force) */
            TEST_ASSERT_TRUE(captured[i].event_count > 5);
        }
    }
}

/* Brute force sans scan prealable -> pas de chaine. */
void test_bruteforce_without_scan_no_chain(void) {
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.9", 1000 + (int64_t)i * 500, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(1, count_rule("ssh_bruteforce"));
    TEST_ASSERT_EQUAL_INT(0, count_rule("attack_chain"));
}

/* Scan puis brute force bien plus tard (hors fenetre de correlation) -> pas de chaine. */
void test_scan_then_late_bruteforce_no_chain(void) {
    for (int i = 0; i < 10; i++) {
        char target[64];
        snprintf(target, sizeof(target), "cible-ssh:%d", 20 + i);
        event_t e = port_probe("203.0.113.9", target, 1000 + (int64_t)i * 200, i + 1);
        detection_process_event(eng, &e);
    }
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.9", 600000 + (int64_t)i * 500, 100 + i);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, count_rule("attack_chain"));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bruteforce_raises_one_alert);
    RUN_TEST(test_below_threshold_no_alert);
    RUN_TEST(test_slow_attempts_no_alert);
    RUN_TEST(test_two_ips_counted_separately);
    RUN_TEST(test_portscan_raises_one_alert);
    RUN_TEST(test_same_port_repeated_no_alert);
    RUN_TEST(test_portscan_slow_no_alert);
    RUN_TEST(test_scan_then_bruteforce_is_chained);
    RUN_TEST(test_bruteforce_without_scan_no_chain);
    RUN_TEST(test_scan_then_late_bruteforce_no_chain);
    return UNITY_END();
}
