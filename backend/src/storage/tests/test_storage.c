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

/* Fabrique un event d'exemple (un echec de login SSH). */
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

/* 1) Ranger un event doit lui donner un id > 0. */
void test_add_event_assigns_positive_id(void) {
    event_t e = sample_event();
    int64_t id = 0;

    TEST_ASSERT_EQUAL_INT(0, storage_add_event(st, &e, &id));
    TEST_ASSERT_TRUE(id > 0);
}

/* 2) Ce qu'on range, on doit le relire a l'identique. */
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

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_add_event_assigns_positive_id);
    RUN_TEST(test_stored_event_can_be_read_back);
    return UNITY_END();
}
