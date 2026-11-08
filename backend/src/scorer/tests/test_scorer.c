/* Tests du scoreur (domaine B. Coeur).
 * Compare une verite terrain (JSONL) aux alertes -> matrice de confusion.
 */
#include "unity.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "siem/scorer.h"

/* Unity n'est pas compile avec UNITY_INCLUDE_DOUBLE (projet entier, pas
 * seulement ce module) : comparaison manuelle pour les scores en double. */
static void assert_double_eq(double expected, double actual) {
    TEST_ASSERT_TRUE(fabs(expected - actual) < 0.001);
}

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

/* --- Detectabilite (note composite 0 a 100, voir backend/src/scorer/CLAUDE.md) --- */

static alert_t make_alert_full(const char *rule, const char *mitre, const char *actor,
                               int64_t ts_ms, event_severity_t severity, double confidence,
                               int64_t chain_id) {
    alert_t a = {0};
    strcpy(a.rule, rule);
    strcpy(a.mitre, mitre);
    strcpy(a.actor, actor);
    a.timestamp_ms = ts_ms;
    a.last_seen_ms = ts_ms;
    a.repeat_count = 1;
    a.severity = severity;
    a.confidence = confidence;
    a.chain_id = chain_id;
    return a;
}

/* P1 : aucune alerte rattachee -> D = 0, tous les facteurs a 0, pas detectee. */
void test_detectability_is_zero_with_no_matching_alert(void) {
    write_ground_truth("{ \"technique\":\"data_exfil\", \"start_ms\":1000000, "
                       "\"end_ms\":1010000 }\n");

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, NULL, 0, &rep));
    assert_double_eq(0.0, rep.results[0].detectability);
    assert_double_eq(0.0, rep.results[0].f_identification);
    assert_double_eq(0.0, rep.results[0].f_speed);
    assert_double_eq(0.0, rep.results[0].f_depth);
    assert_double_eq(0.0, rep.results[0].f_confidence);
    assert_double_eq(0.0, rep.results[0].f_escalation);
    TEST_ASSERT_EQUAL_INT(SCORER_MATCH_NONE, rep.results[0].match_kind);
    TEST_ASSERT_EQUAL_INT64(-1, rep.results[0].first_signal_ms);
}

/* Exemple 1 du design : ssh_bruteforce identifie 4s apres le debut, suivi
 * d'un attack_chain -> identification exacte + escalade -> D tres haut. */
void test_detectability_high_with_fast_exact_match_and_escalation(void) {
    write_ground_truth("{ \"technique\":\"ssh_bruteforce\", \"mitre\":\"T1110.001\", "
                       "\"attacker\":\"10.10.0.66\", \"start_ms\":1000000, "
                       "\"end_ms\":1045000 }\n");

    alert_t alerts[] = {
        make_alert_full("ssh_bruteforce", "T1110.001", "10.10.0.66", 1004000, SEVERITY_HIGH, 0.9,
                        0),
        make_alert_full("attack_chain", "", "10.10.0.66", 1004500, SEVERITY_HIGH, 0.95, 7),
    };
    /* le chain reprend un event de la detection : c'est ce qui prouve
     * l'escalade (meme preuve, pas juste meme acteur/fenetre). */
    alerts[0].event_ids[0] = 1;
    alerts[0].event_count = 1;
    alerts[1].event_ids[0] = 1;
    alerts[1].event_count = 1;

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 2, &rep));
    TEST_ASSERT_EQUAL_INT(SCORER_MATCH_EXACT, rep.results[0].match_kind);
    assert_double_eq(1.0, rep.results[0].f_identification);
    assert_double_eq(1.0, rep.results[0].f_escalation);
    TEST_ASSERT_TRUE(rep.results[0].detectability >= 75.0);
    TEST_ASSERT_TRUE(rep.results[0].detectability <= 100.0);
}

/* Alerte rattachee dont le nom de regle differe mais le MITRE correspond :
 * credit partiel (0.6), jamais le plein 1.0 de l'identification exacte. */
void test_detectability_gives_partial_credit_for_a_mitre_family_match(void) {
    write_ground_truth("{ \"technique\":\"sql_injection\", \"mitre\":\"T1190\", "
                       "\"attacker\":\"10.10.0.66\", \"start_ms\":1000000, "
                       "\"end_ms\":1010000 }\n");

    alert_t alerts[] = {
        make_alert_full("sqli_union", "T1190", "10.10.0.66", 1002000, SEVERITY_HIGH, 0.7, 0),
    };

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 1, &rep));
    TEST_ASSERT_EQUAL_INT(SCORER_MATCH_MITRE, rep.results[0].match_kind);
    assert_double_eq(0.6, rep.results[0].f_identification);
}

/* Plus de regles distinctes rattachees -> profondeur plus haute (1 - 0.5^n). */
void test_detectability_depth_grows_with_distinct_rules(void) {
    write_ground_truth("{ \"technique\":\"port_scan\", \"attacker\":\"10.10.0.66\", "
                       "\"start_ms\":1000000, \"end_ms\":1010000 }\n");

    alert_t one_rule[] = {
        make_alert_full("port_scan", "T1046", "10.10.0.66", 1001000, SEVERITY_MEDIUM, 0.8, 0),
    };
    scorer_report_t rep_one;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, one_rule, 1, &rep_one));

    alert_t two_rules[] = {
        make_alert_full("port_scan", "T1046", "10.10.0.66", 1001000, SEVERITY_MEDIUM, 0.8, 0),
        make_alert_full("service_version_scan", "T1046", "10.10.0.66", 1003000, SEVERITY_MEDIUM,
                        0.8, 0),
    };
    scorer_report_t rep_two;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, two_rules, 2, &rep_two));

    TEST_ASSERT_EQUAL_UINT8(1, rep_one.results[0].distinct_rules);
    TEST_ASSERT_EQUAL_UINT8(2, rep_two.results[0].distinct_rules);
    TEST_ASSERT_TRUE(rep_two.results[0].f_depth > rep_one.results[0].f_depth);
    /* P3, monotonie : une alerte de plus ne fait jamais baisser D. */
    TEST_ASSERT_TRUE(rep_two.results[0].detectability >= rep_one.results[0].detectability);
}

/* Une alerte d'un port_scan juste avant ne doit pas gonfler la profondeur
 * d'un ssh_bruteforce qui la suit (regle d'exclusivite). */
void test_detectability_does_not_borrow_an_earlier_actions_alert(void) {
    /* Les fenetres se chevauchent (action1 tolere jusqu'a 1010000, action2 des
     * 1009000) : l'alerte port_scan tombe dans ce chevauchement, exactement
     * le cas que la regle d'exclusivite doit trancher. */
    write_ground_truth(
        "{ \"technique\":\"port_scan\", \"attacker\":\"10.10.0.66\", \"start_ms\":1000000, "
        "\"end_ms\":1005000 }\n{ \"technique\":\"ssh_bruteforce\", \"attacker\":\"10.10.0.66\", "
        "\"start_ms\":1010000, \"end_ms\":1045000 }\n");

    alert_t alerts[] = {
        make_alert_full("port_scan", "T1046", "10.10.0.66", 1009500, SEVERITY_MEDIUM, 0.8, 0),
        make_alert_full("ssh_bruteforce", "T1110.001", "10.10.0.66", 1014000, SEVERITY_HIGH, 0.9,
                        0),
    };

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 2, &rep));
    TEST_ASSERT_EQUAL_UINT8(1, rep.results[0].distinct_rules); /* port_scan */
    TEST_ASSERT_EQUAL_UINT8(1, rep.results[1].distinct_rules); /* ssh_bruteforce seulement */
}

/* Agregation par technique : deux lancements de la meme technique, l'un
 * identifie et l'autre non -> instable, moyenne entre les deux. */
void test_detectability_aggregates_by_technique_and_flags_instability(void) {
    write_ground_truth(
        "{ \"technique\":\"xss_reflected\", \"attacker\":\"10.10.0.66\", \"start_ms\":1000000, "
        "\"end_ms\":1005000 }\n{ \"technique\":\"xss_reflected\", \"attacker\":\"10.10.0.66\", "
        "\"start_ms\":2000000, \"end_ms\":2005000 }\n");

    alert_t alerts[] = {
        make_alert_full("xss_reflected", "T1059.007", "10.10.0.66", 1001000, SEVERITY_HIGH, 0.7, 0),
        /* rien pour le 2e lancement */
    };

    scorer_report_t rep;
    TEST_ASSERT_EQUAL_INT(0, scorer_compute(GT_PATH, alerts, 1, &rep));
    TEST_ASSERT_EQUAL_INT(1, (int)rep.technique_count);
    TEST_ASSERT_EQUAL_STRING("xss_reflected", rep.techniques[0].technique);
    TEST_ASSERT_EQUAL_INT(2, (int)rep.techniques[0].runs);
    TEST_ASSERT_EQUAL_INT(1, (int)rep.techniques[0].runs_identified);
    TEST_ASSERT_TRUE(rep.techniques[0].unstable);
    assert_double_eq((rep.results[0].detectability + rep.results[1].detectability) / 2.0,
                     rep.techniques[0].d_mean);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_matched_alert_is_true_positive);
    RUN_TEST(test_unmatched_action_is_false_negative);
    RUN_TEST(test_extra_alert_is_false_positive);
    RUN_TEST(test_alert_outside_window_does_not_match);
    RUN_TEST(test_detectability_is_zero_with_no_matching_alert);
    RUN_TEST(test_detectability_high_with_fast_exact_match_and_escalation);
    RUN_TEST(test_detectability_gives_partial_credit_for_a_mitre_family_match);
    RUN_TEST(test_detectability_depth_grows_with_distinct_rules);
    RUN_TEST(test_detectability_does_not_borrow_an_earlier_actions_alert);
    RUN_TEST(test_detectability_aggregates_by_technique_and_flags_instability);
    return UNITY_END();
}
