#include "models.h"
#include "mid_lvl.h"
#include "low_lvl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ControlWordTest {
    char* name;
    Group* group;
    int testing_slot_idx;
    unsigned char new_part;

    unsigned long expected_result;
} ControlWordTest;

typedef struct IncrIdxLoopTest {
    char* name;
    int start_idx;
    int len;
} IncrIdxLoopTest;

int test_update_control_word(void);
int test_incr_idx_looped(void);
void print_binary(unsigned long n);
void print_decimal(char* binary_string);

int main(void) {
    int res = 0;
    res = test_update_control_word();
    if (res != 0) {
        printf("TEST: test_update_control_word failed \n");
        return 1;
    }
    printf("TEST: test_update_control_word success \n");

    res = test_incr_idx_looped();
    if (res != 0) {
        printf("TEST: test_incr_idx_looped failed \n");
        return 1;
    }
    printf("TEST: test_incr_idx_looped success \n");

    return 0;
}

int test_update_control_word(void) {
    int tests_amount = 2;
    ControlWordTest* tests = malloc(sizeof(ControlWordTest) * tests_amount);

    // success_new_value
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    tests[0].name = "success_new_value";
    tests[0].testing_slot_idx = 1;
    tests[0].new_part = (unsigned char)85;
    tests[0].expected_result = 9247438699275255936UL;

    // success_dead_value
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    tests[1].name = "success_dead_value";
    tests[1].testing_slot_idx = 4;
    tests[1].new_part = (unsigned char)254;
    tests[1].expected_result = 9259542125387743360UL;

    for (int i = 0; i < tests_amount; i++) {
        ControlWordTest test = tests[i];
        Group* group = test.group;
        
        update_control_word(group, test.testing_slot_idx, test.new_part);
        if (group->control_word != test.expected_result) {
            printf("TEST: test_update_control_word: test '%s' expected %lu, got %lu \n", test.name, test.expected_result, group->control_word);
            return -1;
        }
        free(group);
    }
    free(tests);

    return 0;
}

int test_incr_idx_looped(void) {
    int tests_amount = 2;
    IncrIdxLoopTest* tests = malloc(sizeof(IncrIdxLoopTest) * tests_amount);

    // success_8
    tests[0].name = "success_8";
    tests[0].start_idx = 3;
    tests[0].len = 8;

    // success_32
    tests[1].name = "success_32";
    tests[1].start_idx = 15;
    tests[1].len = 32;

    for (int i = 0; i < tests_amount; i++) {
        IncrIdxLoopTest test = tests[i];

        int* results = calloc(test.len, sizeof(int));
        results[test.start_idx] = 1;
        int j = -1;
        int step = 1;
        int offset = step;
        while (step < test.len) {            
            j = incr_idx_looped(test.start_idx, offset, test.len);
            if (results[j] == 1) {
                printf("TEST: test_incr_idx_looped: test '%s' twice visited same idx %d \n", test.name, j);
                return -1;
            }
            results[j] = 1;
            step++;
            offset += step;
        }

        for (int i = 0; i < test.len; i++) {
            if (results[i] != 1) {
                printf("TEST: test_incr_idx_looped: test '%s' not visited idx %d \n", test.name, i);
                return -1;
            }
        }
        free(results);
    }
    free(tests);

    return 0;
}

void print_binary(unsigned long n) {
    printf("------------ \n");
    printf("print_binary: ");
    int bits_count = 0;
    for (int p = 63; p >= 0; p--) {
        if ((n >> p) & 1 == 1) {
            printf("1");
        }
        else {
            printf("0");
        }
        bits_count++;

        if (bits_count == 8) {
            printf(" ");
            bits_count = 0;
        }
    }
    printf("\n");
    printf("------------ \n");
}

void print_decimal(char* binary_string) {
    unsigned long result = 0;

    int j = 63;
    for (int i = 0; i < strlen(binary_string); i++) {
        if (binary_string[i] == ' ') {
            continue;
        }
        if (binary_string[i] == '\0') {
            break;
        }

        if (binary_string[i] == '0') {
            j--;
            continue;
        }
        if (binary_string[i] == '1') {
            result |= (1UL << j--);
        }
    }

    printf("print_decimal: %lu \n", result);
}