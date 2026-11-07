/* Tests du module storage (domaine B. Coeur).
 * Base jetable : SQLite ":memory:" -> vit en RAM, disparait a la fin du test.
 */
#include "unity.h"

#include <stdio.h>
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
    strcpy(a.mitre, "T1110.001");
    strcpy(a.actor, "203.0.113.5");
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
    TEST_ASSERT_EQUAL_STRING("T1110.001", list[0].mitre);
    TEST_ASSERT_EQUAL_STRING("203.0.113.5", list[0].actor);
    TEST_ASSERT_EQUAL_INT64(1700000005000, list[0].last_seen_ms);
    TEST_ASSERT_EQUAL_INT(1, list[0].repeat_count);
    TEST_ASSERT_EQUAL_INT(SEVERITY_HIGH, list[0].severity);
    TEST_ASSERT_TRUE(list[0].confidence > 0.49 && list[0].confidence < 0.51);
    TEST_ASSERT_EQUAL_INT(3, (int)list[0].event_count);
    TEST_ASSERT_EQUAL_INT64(11, list[0].event_ids[0]);
    TEST_ASSERT_EQUAL_INT64(22, list[0].event_ids[1]);
    TEST_ASSERT_EQUAL_INT64(33, list[0].event_ids[2]);
    TEST_ASSERT_TRUE(list[0].id > 0);

    storage_free_list(list);
}

void test_repeated_alert_for_the_same_rule_and_actor_merges_instead_of_duplicating(void) {
    alert_t a = sample_alert();
    a.timestamp_ms = 1000;
    storage_add_alert(st, &a, NULL);

    alert_t b = sample_alert();
    b.timestamp_ms = 5000; /* dans la fenetre de fusion */
    b.event_ids[0] = 44;
    b.event_count = 1;
    storage_add_alert(st, &b, NULL);

    alert_t *list = NULL;
    size_t count = 0;
    TEST_ASSERT_EQUAL_INT(0, storage_list_alerts(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(1, (int)count);                /* une seule ligne, pas deux */
    TEST_ASSERT_EQUAL_INT64(1000, list[0].timestamp_ms); /* premiere vue inchangee */
    TEST_ASSERT_EQUAL_INT64(5000, list[0].last_seen_ms); /* derniere vue mise a jour */
    TEST_ASSERT_EQUAL_INT(2, list[0].repeat_count);
    storage_free_list(list);
}

void test_repeated_alert_long_after_the_merge_window_opens_a_new_one(void) {
    alert_t a = sample_alert();
    a.timestamp_ms = 1000;
    storage_add_alert(st, &a, NULL);

    alert_t b = sample_alert();
    b.timestamp_ms = 1000 + 600000; /* loin apres la fenetre de fusion */
    storage_add_alert(st, &b, NULL);

    alert_t *list = NULL;
    size_t count = 0;
    TEST_ASSERT_EQUAL_INT(0, storage_list_alerts(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(2, (int)count);
    storage_free_list(list);
}

void test_repeated_alert_for_a_different_actor_opens_a_new_one(void) {
    alert_t a = sample_alert();
    a.timestamp_ms = 1000;
    storage_add_alert(st, &a, NULL);

    alert_t b = sample_alert();
    strcpy(b.actor, "203.0.113.6");
    b.timestamp_ms = 1500;
    storage_add_alert(st, &b, NULL);

    alert_t *list = NULL;
    size_t count = 0;
    TEST_ASSERT_EQUAL_INT(0, storage_list_alerts(st, 0, 10, &list, &count));
    TEST_ASSERT_EQUAL_INT(2, (int)count);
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

/* ---------- Archivage ---------- */

/* Un event a une date donnee (pour tester le tri par anciennete). */
static event_t event_at(int64_t ts_ms) {
    event_t e = sample_event();
    e.timestamp_ms = ts_ms;
    return e;
}

/* Archive ce qui est ancien, le retire de la base, le garde dans un fichier. */
void test_archive_exports_and_purges(void) {
    event_t e1 = event_at(1000);
    event_t e2 = event_at(2000);
    event_t recent = event_at(10000);
    storage_add_event(st, &e1, NULL);
    storage_add_event(st, &e2, NULL);
    storage_add_event(st, &recent, NULL);

    alert_t a = {0};
    strcpy(a.rule, "ssh_bruteforce");
    a.timestamp_ms = 1500;
    a.severity = SEVERITY_HIGH;
    a.confidence = 0.9;
    a.event_count = 0;
    storage_add_alert(st, &a, NULL);

    size_t archived = 0;
    TEST_ASSERT_EQUAL_INT(0, storage_archive(st, 5000, "/tmp", &archived));
    TEST_ASSERT_EQUAL_INT(3, (int)archived); /* 2 events + 1 alerte */

    /* la base ne garde que ce qui est recent */
    event_t *ev = NULL;
    size_t ev_count = 0;
    storage_list_events(st, 0, 100, &ev, &ev_count);
    TEST_ASSERT_EQUAL_INT(1, (int)ev_count);
    TEST_ASSERT_EQUAL_INT64(10000, ev[0].timestamp_ms);
    storage_free_list(ev);

    alert_t *al = NULL;
    size_t al_count = 0;
    storage_list_alerts(st, 0, 100, &al, &al_count);
    TEST_ASSERT_EQUAL_INT(0, (int)al_count);
    storage_free_list(al);

    /* le fichier d'archive existe et n'est pas vide */
    FILE *f = fopen("/tmp/archive-5000.jsonl", "r");
    TEST_ASSERT_NOT_NULL(f);
    fseek(f, 0, SEEK_END);
    TEST_ASSERT_TRUE(ftell(f) > 0);
    fclose(f);
    remove("/tmp/archive-5000.jsonl");
}

/* Rien d'ancien -> rien archive, rien supprime, pas de fichier. */
void test_archive_nothing_to_do(void) {
    event_t recent = event_at(10000);
    storage_add_event(st, &recent, NULL);

    size_t archived = 99;
    TEST_ASSERT_EQUAL_INT(0, storage_archive(st, 5000, "/tmp", &archived));
    TEST_ASSERT_EQUAL_INT(0, (int)archived);

    event_t *ev = NULL;
    size_t ev_count = 0;
    storage_list_events(st, 0, 100, &ev, &ev_count);
    TEST_ASSERT_EQUAL_INT(1, (int)ev_count);
    storage_free_list(ev);

    TEST_ASSERT_NULL(fopen("/tmp/archive-5000.jsonl", "r"));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_add_event_assigns_positive_id);
    RUN_TEST(test_stored_event_can_be_read_back);
    RUN_TEST(test_add_alert_assigns_positive_id);
    RUN_TEST(test_stored_alert_can_be_read_back);
    RUN_TEST(test_repeated_alert_for_the_same_rule_and_actor_merges_instead_of_duplicating);
    RUN_TEST(test_repeated_alert_long_after_the_merge_window_opens_a_new_one);
    RUN_TEST(test_repeated_alert_for_a_different_actor_opens_a_new_one);
    RUN_TEST(test_add_rejected_assigns_positive_id);
    RUN_TEST(test_stored_rejected_can_be_read_back);
    RUN_TEST(test_archive_exports_and_purges);
    RUN_TEST(test_archive_nothing_to_do);
    return UNITY_END();
}
