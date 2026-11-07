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

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_collector_tail_open_waits_until_the_file_exists);
    RUN_TEST(test_collector_tail_open_gives_up_once_stopped);

    return UNITY_END();
}
