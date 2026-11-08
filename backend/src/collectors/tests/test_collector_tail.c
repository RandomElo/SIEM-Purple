#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <unity.h>

#include "../collector_tail.h"

static char temp_path[256];

void setUp(void) {
    (void)snprintf(temp_path, sizeof(temp_path), "/tmp/siem_test_tail_%d.log", (int)getpid());
    (void)remove(temp_path);
}

void tearDown(void) {
    (void)remove(temp_path);
}

static void *create_file_after_delay(void *argument) {
    (void)argument;
    usleep(80 * 1000);

    FILE *output = fopen(temp_path, "w");
    TEST_ASSERT_NOT_NULL(output);
    fputs("hello\n", output);
    fclose(output);

    return NULL;
}

void test_collector_tail_open_waits_until_the_file_exists(void) {
    volatile int running = 1;
    pthread_t creator;

    TEST_ASSERT_EQUAL_INT(0, pthread_create(&creator, NULL, create_file_after_delay, NULL));

    FILE *input = collector_tail_open(temp_path, &running, 5);
    TEST_ASSERT_NOT_NULL(input);

    char line[64];
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));
    TEST_ASSERT_EQUAL_STRING("hello\n", line);

    fclose(input);
    pthread_join(creator, NULL);
}

static void *stop_soon(void *argument) {
    volatile int *running = argument;

    usleep(40 * 1000);
    *running = 0;

    return NULL;
}

void test_collector_tail_open_gives_up_once_stopped(void) {
    volatile int running = 1;
    pthread_t stopper;

    /* No file is ever created: the open must give up as soon as `running`
     * drops to 0, instead of waiting forever. */
    TEST_ASSERT_EQUAL_INT(0, pthread_create(&stopper, NULL, stop_soon, (int *)&running));

    FILE *input = collector_tail_open(temp_path, &running, 5);
    TEST_ASSERT_NULL(input);

    pthread_join(stopper, NULL);
}

/* --- collector_tail_recover : deux façons dont un flux déjà ouvert se
 * retrouve bloqué à une position qui ne correspond plus à rien, et ne lit
 * plus jamais rien même une fois le fichier reparti à grossir : --- */

/* 1. Tronqué EN PLACE (même inode, `truncate -s 0` manuel ou `logrotate
 *    copytruncate`) : la position de lecture dépasse la nouvelle taille. */
void test_collector_tail_recover_rewinds_a_file_truncated_in_place(void) {
    FILE *output = fopen(temp_path, "w");
    TEST_ASSERT_NOT_NULL(output);
    fputs("ligne 1\nligne 2\nligne 3\n", output);
    fclose(output);

    FILE *input = fopen(temp_path, "r");
    TEST_ASSERT_NOT_NULL(input);
    char line[64];
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input)); /* avance la position de lecture */
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));

    output = fopen(temp_path, "w"); /* troncature en place : le fichier redevient tout petit */
    TEST_ASSERT_NOT_NULL(output);
    fputs("nouvelle ligne\n", output);
    fclose(output);

    TEST_ASSERT_EQUAL_INT(1, collector_tail_recover(&input, temp_path));
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));
    TEST_ASSERT_EQUAL_STRING("nouvelle ligne\n", line);

    fclose(input);
}

/* 2. SUPPRIME puis RECREE au meme chemin (nouvel inode) : le descripteur
 *    ouvert pointe toujours sur l'ancien fichier (toujours valide tant qu'il
 *    reste ouvert, mais plus jamais ecrit) ; vu en vrai sur ce projet quand
 *    un conteneur du labo redemarre pendant que le SIEM tourne deja. */
void test_collector_tail_recover_reopens_a_file_deleted_and_recreated(void) {
    FILE *output = fopen(temp_path, "w");
    TEST_ASSERT_NOT_NULL(output);
    fputs("ancienne ligne\n", output);
    fclose(output);

    FILE *input = fopen(temp_path, "r");
    TEST_ASSERT_NOT_NULL(input);
    char line[64];
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));

    TEST_ASSERT_EQUAL_INT(0, remove(temp_path)); /* le fichier disparait du chemin... */
    output = fopen(temp_path, "w");              /* ...puis un autre prend sa place */
    TEST_ASSERT_NOT_NULL(output);
    fputs("ligne du nouveau fichier\n", output);
    fclose(output);

    TEST_ASSERT_EQUAL_INT(1, collector_tail_recover(&input, temp_path));
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));
    TEST_ASSERT_EQUAL_STRING("ligne du nouveau fichier\n", line);

    fclose(input);
}

void test_collector_tail_recover_leaves_a_growing_file_alone(void) {
    FILE *output = fopen(temp_path, "w");
    TEST_ASSERT_NOT_NULL(output);
    fputs("ligne 1\n", output);
    fclose(output);

    FILE *input = fopen(temp_path, "r");
    TEST_ASSERT_NOT_NULL(input);
    char line[64];
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));

    TEST_ASSERT_EQUAL_INT(0, collector_tail_recover(&input, temp_path));

    /* le fichier grandit normalement : la position de lecture n'a pas bouge */
    output = fopen(temp_path, "a");
    TEST_ASSERT_NOT_NULL(output);
    fputs("ligne 2\n", output);
    fclose(output);

    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));
    TEST_ASSERT_EQUAL_STRING("ligne 2\n", line);

    fclose(input);
}

/* Le chemin disparait sans etre recree tout de suite (course possible juste
 * apres un `remove`) : pas de plantage, le flux n'est pas touche, on
 * retentera au prochain appel. */
void test_collector_tail_recover_leaves_the_stream_alone_when_the_path_is_momentarily_gone(void) {
    FILE *output = fopen(temp_path, "w");
    TEST_ASSERT_NOT_NULL(output);
    fputs("ligne 1\n", output);
    fclose(output);

    FILE *input = fopen(temp_path, "r");
    TEST_ASSERT_NOT_NULL(input);
    char line[64];
    TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), input));

    TEST_ASSERT_EQUAL_INT(0, remove(temp_path));

    TEST_ASSERT_EQUAL_INT(0, collector_tail_recover(&input, temp_path));

    fclose(input);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_collector_tail_open_waits_until_the_file_exists);
    RUN_TEST(test_collector_tail_open_gives_up_once_stopped);
    RUN_TEST(test_collector_tail_recover_rewinds_a_file_truncated_in_place);
    RUN_TEST(test_collector_tail_recover_reopens_a_file_deleted_and_recreated);
    RUN_TEST(test_collector_tail_recover_leaves_a_growing_file_alone);
    RUN_TEST(test_collector_tail_recover_leaves_the_stream_alone_when_the_path_is_momentarily_gone);

    return UNITY_END();
}
