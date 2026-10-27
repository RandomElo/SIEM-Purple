/* Tests du moteur de detection (domaine B. Coeur).
 * Regle testee : brute force SSH (fenetre glissante).
 * Le temps vient de event->timestamp_ms, jamais de l'horloge.
 */
#include "unity.h"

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

/* Cree un moteur neuf AVANT chaque test... */
void setUp(void) {
    captured_count = 0;
    eng = detection_create(on_alert, NULL);
}

/* ...et le libere APRES chaque test (toujours appele, meme si le test echoue). */
void tearDown(void) {
    detection_destroy(eng);
    eng = NULL;
}

/* Fabrique un echec de login SSH depuis une IP, a un instant donne. */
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

/* 5 echecs de la meme IP en 4 s -> une alerte ssh_bruteforce HIGH. */
void test_bruteforce_raises_one_alert(void) {
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.5", 1000 + (int64_t)i * 1000, i + 1);
        TEST_ASSERT_EQUAL_INT(0, detection_process_event(eng, &e));
    }

    TEST_ASSERT_EQUAL_INT(1, (int)captured_count);
    TEST_ASSERT_EQUAL_STRING("ssh_bruteforce", captured[0].rule);
    TEST_ASSERT_EQUAL_INT(SEVERITY_HIGH, captured[0].severity);
    TEST_ASSERT_EQUAL_INT(5, (int)captured[0].event_count);
    TEST_ASSERT_EQUAL_INT64(1, captured[0].event_ids[0]);
    TEST_ASSERT_EQUAL_INT64(5, captured[0].event_ids[4]);
}

/* 4 echecs seulement -> sous le seuil, pas d'alerte. */
void test_below_threshold_no_alert(void) {
    for (int i = 0; i < 4; i++) {
        event_t e = auth_fail("203.0.113.5", 1000 + (int64_t)i * 1000, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

/* 5 echecs mais 1 par minute -> trop etales, jamais 5 dans la fenetre. */
void test_slow_attempts_no_alert(void) {
    for (int i = 0; i < 5; i++) {
        event_t e = auth_fail("203.0.113.5", (int64_t)i * 60000, i + 1);
        detection_process_event(eng, &e);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

/* 4 echecs sur 2 IP differentes -> chaque IP compte separement, pas d'alerte. */
void test_two_ips_counted_separately(void) {
    for (int i = 0; i < 4; i++) {
        event_t a = auth_fail("10.0.0.1", 1000 + (int64_t)i * 100, i + 1);
        event_t b = auth_fail("10.0.0.2", 1000 + (int64_t)i * 100, i + 100);
        detection_process_event(eng, &a);
        detection_process_event(eng, &b);
    }
    TEST_ASSERT_EQUAL_INT(0, (int)captured_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bruteforce_raises_one_alert);
    RUN_TEST(test_below_threshold_no_alert);
    RUN_TEST(test_slow_attempts_no_alert);
    RUN_TEST(test_two_ips_counted_separately);
    return UNITY_END();
}
