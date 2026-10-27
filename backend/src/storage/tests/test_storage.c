/* Tests du module storage (domaine B. Coeur).
 * Base jetable : SQLite ":memory:" -> vit en RAM, disparait a la fin du test.
 */
#include "unity.h"

#include <string.h>

#include "siem/storage.h"

static storage_t *st;

/* Appelee automatiquement par Unity AVANT chaque test. */
void setUp(void) {
    TEST_ASSERT_EQUAL_INT(0, storage_open(":memory:", &st));
}

/* Appelee automatiquement par Unity APRES chaque test. */
void tearDown(void) {
    storage_close(st);
}

/* ---------- Events ---------- */

static event_t sample_event(void) {
    event_t e = {0};
    e.timestamp_ms = 1700000000000; /* une date fixe, pour un test deterministe */
    e.source = SOURCE_AUTH;
    e.type = EVENT_AUTH_FAIL;
    strcpy(e.actor, "203.0.113.5");
    strcpy(e.target, "server01");
    e.severity = SEVERITY_MEDIUM;
    strcpy(e.raw, "Failed password for root from 203.0.113.5");
    strcpy(e.details_json, "{\"user\":\"root\"}");
    return e;
}

void test_add_event_assigns_positive_id(void) {
    event_t e = sample_event();
    int64_t id = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_add_event(st, &e, &id));
    TEST_ASSERT_TRUE(id > 0);
}

void test_stored_event_can_be_read_back(void) {
    event_t e = sample_event();
    storage_add_event(st, &e, NULL);

    event_t *list = NULL;
    size_t count = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_list_events(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(1, (int)count);
    TEST_ASSERT_EQUAL_INT64(1700000000000, list[0].timestamp_ms);
    TEST_ASSERT_EQUAL_INT(SOURCE_AUTH, list[0].source);
    TEST_ASSERT_EQUAL_INT(EVENT_AUTH_FAIL, list[0].type);
    TEST_ASSERT_EQUAL_STRING("203.0.113.5", list[0].actor);
    TEST_ASSERT_EQUAL_STRING("server01", list[0].target);
    TEST_ASSERT_TRUE(list[0].id > 0);

    storage_free_list(list);
}

/* ---------- Alertes ---------- */

static alert_t sample_alert(void) {
    alert_t a = {0};
    strcpy(a.rule, "ssh_bruteforce");
    a.timestamp_ms = 1700000005000;
    a.severity = SEVERITY_HIGH;
    a.confidence = 0.5;
    a.event_ids[0] = 11;
    a.event_ids[1] = 22;
    a.event_ids[2] = 33;
    a.event_count = 3;
    a.chain_id = 0;
    return a;
}

void test_add_alert_assigns_positive_id(void) {
    alert_t a = sample_alert();
    int64_t id = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_add_alert(st, &a, &id));
    TEST_ASSERT_TRUE(id > 0);
}

void test_stored_alert_can_be_read_back(void) {
    alert_t a = sample_alert();
    storage_add_alert(st, &a, NULL);

    alert_t *list = NULL;
    size_t count = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_list_alerts(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(1, (int)count);
    TEST_ASSERT_EQUAL_STRING("ssh_bruteforce", list[0].rule);
    TEST_ASSERT_EQUAL_INT(SEVERITY_HIGH, list[0].severity);
    TEST_ASSERT_TRUE(list[0].confidence > 0.49 && list[0].confidence < 0.51);
    TEST_ASSERT_EQUAL_INT(3, (int)list[0].event_count);
    TEST_ASSERT_EQUAL_INT64(11, list[0].event_ids[0]);
    TEST_ASSERT_EQUAL_INT64(22, list[0].event_ids[1]);
    TEST_ASSERT_EQUAL_INT64(33, list[0].event_ids[2]);
    TEST_ASSERT_TRUE(list[0].id > 0);

    storage_free_list(list);
}

/* ---------- Lignes rejetees ---------- */

static rejected_line_t sample_rejected(void) {
    rejected_line_t r = {0};
    r.timestamp_ms = 1700000009000;
    r.source = SOURCE_NETWORK;
    strcpy(r.raw, "ligne bizarre qu'aucun parser n'a comprise");
    strcpy(r.reason, "unknown format");
    return r;
}

void test_add_rejected_assigns_positive_id(void) {
    rejected_line_t r = sample_rejected();
    int64_t id = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_add_rejected(st, &r, &id));
    TEST_ASSERT_TRUE(id > 0);
}

void test_stored_rejected_can_be_read_back(void) {
    rejected_line_t r = sample_rejected();
    storage_add_rejected(st, &r, NULL);

    rejected_line_t *list = NULL;
    size_t count = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_list_rejected(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(1, (int)count);
    TEST_ASSERT_EQUAL_INT(SOURCE_NETWORK, list[0].source);
    TEST_ASSERT_EQUAL_STRING("ligne bizarre qu'aucun parser n'a comprise", list[0].raw);
    TEST_ASSERT_EQUAL_STRING("unknown format", list[0].reason);
    TEST_ASSERT_TRUE(list[0].id > 0);

    storage_free_list(list);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_add_event_assigns_positive_id);
    RUN_TEST(test_stored_event_can_be_read_back);
    RUN_TEST(test_add_alert_assigns_positive_id);
    RUN_TEST(test_stored_alert_can_be_read_back);
    RUN_TEST(test_add_rejected_assigns_positive_id);
    RUN_TEST(test_stored_rejected_can_be_read_back);
    return UNITY_END();
}
