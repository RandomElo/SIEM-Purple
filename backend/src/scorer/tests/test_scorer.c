/* Tests du scoreur (domaine B. Coeur).
 * Compare une verite terrain (JSONL) aux alertes -> matrice de confusion.
 */
#include "unity.h"

#include <stdio.h>
#include <string.h>

#include "siem/scorer.h"

#define GT_PATH "/tmp/siem_scorer_test_gt.jsonl"

/* Ecrit un fichier de verite terrain temporaire pour le test. */
static void write_ground_truth(const char *content) {
    FILE *f = fopen(GT_PATH, "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs(content, f);
    fclose(f);
}

static alert_t make_alert(const char *rule, int64_t ts_ms) {
    alert_t a = {0};
    strcpy(a.rule, rule);
    a.timestamp_ms = ts_ms;
    a.severity = SEVERITY_HIGH;
    a.confidence = 0.9;
    return a;
}

void setUp(void) {}

void tearDown(void) {
    remove(GT_PATH);
}

/* 1 action + 1 alerte qui matche -> 1 vrai positif, temps de detection correct. */
void test_matched_alert_is_true_positive(void) {
    write_ground_truth("{ \"technique\":\"ssh_bruteforce\", \"start_ms\":1000000, "
                       "\"end_ms\":1045000, \"expected_type\":\"auth_fail\" }\n");

    alert_t alerts[] = {make_alert("ssh_bruteforce", 1004000)}; /* 4 s apres le debut */

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 1, &rep));
    TEST_ASSERT_EQUAL_INT(1, (int)rep.true_positives);
    TEST_ASSERT_EQUAL_INT(0, (int)rep.false_negatives);
    TEST_ASSERT_EQUAL_INT(0, (int)rep.false_positives);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.result_count);
    TEST_ASSERT_EQUAL_STRING("ssh_bruteforce", rep.results[0].technique);
    TEST_ASSERT_EQUAL_INT(1, rep.results[0].detected);
    TEST_ASSERT_EQUAL_INT64(4000, rep.results[0].detection_ms);
    TEST_ASSERT_EQUAL_INT64(4000, rep.mean_detection_ms);
}

/* 1 action, aucune alerte -> faux negatif (passe sous le radar). */
void test_unmatched_action_is_false_negative(void) {
    write_ground_truth(
        "{ \"technique\":\"port_scan\", \"start_ms\":2000000, \"end_ms\":2005000 }\n");

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, NULL, 0, &rep));
    TEST_ASSERT_EQUAL_INT(0, (int)rep.true_positives);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.false_negatives);
    TEST_ASSERT_EQUAL_INT(0, (int)rep.false_positives);
    TEST_ASSERT_EQUAL_INT(0, rep.results[0].detected);
    TEST_ASSERT_EQUAL_INT64(-1, rep.results[0].detection_ms);
}

/* Une alerte qui ne correspond a aucune action -> faux positif. */
void test_extra_alert_is_false_positive(void) {
    write_ground_truth(
        "{ \"technique\":\"ssh_bruteforce\", \"start_ms\":1000000, \"end_ms\":1045000 }\n");

    alert_t alerts[] = {
        make_alert("ssh_bruteforce", 1004000), /* matche -> vrai positif */
        make_alert("port_scan", 9999999),      /* ne matche rien -> faux positif */
    };

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 2, &rep));
    TEST_ASSERT_EQUAL_INT(1, (int)rep.true_positives);
    TEST_ASSERT_EQUAL_INT(0, (int)rep.false_negatives);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.false_positives);
}

/* Alerte hors de la fenetre de temps -> action en faux negatif, alerte en faux positif. */
void test_alert_outside_window_does_not_match(void) {
    write_ground_truth(
        "{ \"technique\":\"ssh_bruteforce\", \"start_ms\":1000000, \"end_ms\":1045000 }\n");

    alert_t alerts[] = {make_alert("ssh_bruteforce", 5000000)}; /* bien trop tard */

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 1, &rep));
    TEST_ASSERT_EQUAL_INT(0, (int)rep.true_positives);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.false_negatives);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.false_positives);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_matched_alert_is_true_positive);
    RUN_TEST(test_unmatched_action_is_false_negative);
    RUN_TEST(test_extra_alert_is_false_positive);
    RUN_TEST(test_alert_outside_window_does_not_match);
    return UNITY_END();
}
