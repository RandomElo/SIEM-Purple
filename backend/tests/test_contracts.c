#include <string.h>

#include "siem/alert.h"
#include "siem/collector.h"
#include "siem/detection.h"
#include "siem/event.h"
#include "siem/rejected.h"
#include "siem/scorer.h"
#include "siem/storage.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_event_zero_initialized_is_not_stored(void) {
    event_t event = {0};
    TEST_ASSERT_EQUAL_INT64(0, event.id);
}

static void test_alert_rule_holds_scorer_technique_name(void) {
    TEST_ASSERT_EQUAL(ALERT_RULE_MAX, SCORER_TECHNIQUE_MAX);
}

static void test_severity_levels_are_ordered(void) {
    TEST_ASSERT_TRUE(SEVERITY_INFO < SEVERITY_LOW);
    TEST_ASSERT_TRUE(SEVERITY_LOW < SEVERITY_MEDIUM);
    TEST_ASSERT_TRUE(SEVERITY_MEDIUM < SEVERITY_HIGH);
}

/* A-DECIDER 4.7: an alert holds up to 50 events. */
static void test_alert_holds_up_to_fifty_events(void) {
    TEST_ASSERT_EQUAL_INT(50, ALERT_EVENTS_MAX);
}

/* contracts/api.md, GET /api/rejected: a rejected line keeps the whole raw
 * line an event could have held. */
static void test_rejected_line_keeps_a_full_raw_line(void) {
    rejected_line_t line = {0};
    TEST_ASSERT_EQUAL_size_t(EVENT_RAW_MAX, sizeof(line.raw));
    TEST_ASSERT_EQUAL_INT64(0, line.id);
}

/* Collectors hand rejected lines to the app through their own callback, and
 * storage keeps them. _Generic checks the signatures without referencing the
 * functions, which other modules implement. */
static void test_collectors_take_a_reject_callback(void) {
    TEST_ASSERT_TRUE(_Generic(&collector_start_all,
                              int (*)(collector_event_cb, collector_reject_cb, void *) : 1,
                              default : 0));
}

static void test_storage_keeps_rejected_lines(void) {
    TEST_ASSERT_TRUE(_Generic(&storage_add_rejected,
                              int (*)(storage_t *, const rejected_line_t *, int64_t *) : 1,
                              default : 0));
    TEST_ASSERT_TRUE(_Generic(
        &storage_list_rejected,
        int (*)(storage_t *, int64_t, size_t, rejected_line_t **, size_t *) : 1, default : 0));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_rejected_line_keeps_a_full_raw_line);
    RUN_TEST(test_collectors_take_a_reject_callback);
    RUN_TEST(test_storage_keeps_rejected_lines);
    RUN_TEST(test_event_zero_initialized_is_not_stored);
    RUN_TEST(test_alert_rule_holds_scorer_technique_name);
    RUN_TEST(test_severity_levels_are_ordered);
    RUN_TEST(test_alert_holds_up_to_fifty_events);
    return UNITY_END();
}
