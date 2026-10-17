#include <string.h>

#include "siem/alert.h"
#include "siem/collector.h"
#include "siem/detection.h"
#include "siem/event.h"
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

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_event_zero_initialized_is_not_stored);
    RUN_TEST(test_alert_rule_holds_scorer_technique_name);
    RUN_TEST(test_severity_levels_are_ordered);
    RUN_TEST(test_alert_holds_up_to_fifty_events);
    return UNITY_END();
}
