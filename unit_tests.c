#include "models.h"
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

typedef struct GetMatchingSlotIdxTest {
    char* name;
    Group* group;
    unsigned char h2;
    char* key;

    int expected_result;
} GetMatchingSlotIdxTest;

typedef struct GetFirstAvailableSlotIdxTest {
    char* name;
    Group* group;

    int expected_result;
} GetFirstAvailableSlotIdxTest;

typedef struct GroupHasEmptySlotTest {
    char* name;
    Group* group;
    int testing_slot_idx;
    unsigned char new_part;

    int expected_result;
} GroupHasEmptySlotTest;

typedef struct IsEmptySlotTest {
    char* name;
    Group* group;
    int testing_slot_idx;

    int expected_result;
} IsEmptySlotTest;

typedef struct IsDeadSlotTest {
    char* name;
    Group* group;
    int testing_slot_idx;

    int expected_result;
} IsDeadSlotTest;

int test_update_control_word(void);
int test_incr_idx_looped(void);
int test_get_matching_slot_idx(void);
int test_get_first_available_slot_idx(void);
int test_group_has_empty_slot(void);
int test_is_empty_slot(void);
int test_is_dead_slot(void);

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

    res = test_get_matching_slot_idx();
    if (res != 0) {
        printf("TEST: test_get_matching_slot_idx failed \n");
        return 1;
    }
    printf("TEST: test_get_matching_slot_idx success \n");

    res = test_get_first_available_slot_idx();
    if (res != 0) {
        printf("TEST: test_get_first_available_slot_idx failed \n");
        return 1;
    }
    printf("TEST: test_get_first_available_slot_idx success \n");

    res = test_group_has_empty_slot();
    if (res != 0) {
        printf("TEST: test_group_has_empty_slot failed \n");
        return 1;
    }
    printf("TEST: test_group_has_empty_slot success \n");

    res = test_is_empty_slot();
    if (res != 0) {
        printf("TEST: test_is_empty_slot failed \n");
        return 1;
    }
    printf("TEST: test_is_empty_slot success \n");

    res = test_is_dead_slot();
    if (res != 0) {
        printf("TEST: test_is_dead_slot failed \n");
        return 1;
    }
    printf("TEST: test_is_dead_slot success \n");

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

int test_get_matching_slot_idx(void) {
    int tests_amount = 4;
    GetMatchingSlotIdxTest* tests = malloc(sizeof(GetMatchingSlotIdxTest) * tests_amount);

    // success_single_match
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    tests[0].name = "success_single_match";
    tests[0].h2 = (unsigned char)120;
    tests[0].key = "test_success_single_match";
    update_control_word(tests[0].group, 2, tests[0].h2);
    tests[0].group->slots[2].key = tests[0].key;
    tests[0].expected_result = 2;

    // success_multiple_matches
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    tests[1].name = "success_multiple_matches";
    tests[1].h2 = (unsigned char)117;
    tests[1].key = "test_success_multiple_matches";
    update_control_word(tests[1].group, 1, tests[1].h2);
    tests[1].group->slots[1].key = tests[1].key;
    tests[1].expected_result = 1;
    // делаем дубль h2 с другим ключом
    update_control_word(tests[1].group, 5, tests[1].h2);
    tests[1].group->slots[5].key = "different key";

    // err_no_key
    tests[2].group = calloc(1, sizeof(Group));
    init_control_word(tests[2].group);
    tests[2].name = "err_no_key";
    tests[2].h2 = (unsigned char)93;
    tests[2].key = "test_err_no_key";
    update_control_word(tests[2].group, 3, tests[2].h2);
    tests[2].group->slots[3].key = "different key";
    tests[2].expected_result = -1;

    // err_no_match
    tests[3].group = calloc(1, sizeof(Group));
    init_control_word(tests[3].group);
    tests[3].name = "err_no_match";
    tests[3].h2 = (unsigned char)203;
    tests[3].expected_result = -1;

    for (int i = 0; i < tests_amount; i++) {
        GetMatchingSlotIdxTest test = tests[i];
        Group* group = tests[i].group;

        int res = get_matching_slot_idx(group, test.h2, test.key);
        if (res != test.expected_result) {
            printf("TEST: test_get_matching_slot_idx: test '%s' expected %d, got %d \n", test.name, test.expected_result, res);
            return -1;
        }
        free(group);
    }
    free(tests);

    return 0;
}

int test_get_first_available_slot_idx(void) {
    int tests_amount = 3;
    GetFirstAvailableSlotIdxTest* tests = malloc(sizeof(GetFirstAvailableSlotIdxTest) * tests_amount);

    // success_all_available
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    tests[0].name = "success_all_available";
    tests[0].expected_result = 7;

    // success_idx2_available
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    update_control_word(tests[1].group, 7, (unsigned char)202);
    update_control_word(tests[1].group, 6, (unsigned char)217);
    update_control_word(tests[1].group, 5, (unsigned char)240);
    update_control_word(tests[1].group, 4, (unsigned char)12);
    update_control_word(tests[1].group, 3, (unsigned char)72);
    tests[1].name = "success_idx2_available";
    tests[1].expected_result = 2;

    // err_no_available
    tests[2].group = calloc(1, sizeof(Group));
    init_control_word(tests[2].group);
    update_control_word(tests[2].group, 7, (unsigned char)202);
    update_control_word(tests[2].group, 6, (unsigned char)217);
    update_control_word(tests[2].group, 5, (unsigned char)240);
    update_control_word(tests[2].group, 4, (unsigned char)12);
    update_control_word(tests[2].group, 3, (unsigned char)72);
    update_control_word(tests[2].group, 2, (unsigned char)153);
    update_control_word(tests[2].group, 1, (unsigned char)3);
    update_control_word(tests[2].group, 0, (unsigned char)40);
    tests[2].name = "err_no_available";
    tests[2].expected_result = -1;

    for (int i = 0; i < tests_amount; i++) {
        GetFirstAvailableSlotIdxTest test = tests[i];
        Group* group = test.group;

        int res = get_first_available_slot_idx(group);
        if (res != test.expected_result) {
            printf("TEST: get_first_available_slot_idx: test '%s' expected %d, got %d \n", test.name, test.expected_result, res);
            return -1;
        }
        free(group);
    }
    free(tests);

    return 0;
}

int test_group_has_empty_slot(void) {
    int tests_amount = 2;
    GroupHasEmptySlotTest* tests = malloc(sizeof(GroupHasEmptySlotTest) * tests_amount);

    // has_empty
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    tests[0].name = "has_empty";
    tests[0].expected_result = 1;

    // no_empty
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    tests[1].name = "no_empty";
    tests[1].expected_result = 0;
    update_control_word(tests[1].group, 0, (unsigned char)108);
    update_control_word(tests[1].group, 1, (unsigned char)23);
    update_control_word(tests[1].group, 2, (unsigned char)150);
    update_control_word(tests[1].group, 3, (unsigned char)7);
    update_control_word(tests[1].group, 4, (unsigned char)3);
    update_control_word(tests[1].group, 5, (unsigned char)202);
    update_control_word(tests[1].group, 6, (unsigned char)217);
    update_control_word(tests[1].group, 7, (unsigned char)109);

    for (int i = 0; i < tests_amount; i++) {
        GroupHasEmptySlotTest test = tests[i];
        Group* group = test.group;

        int res = group_has_empty_slot(group);
        if (res != test.expected_result) {
            printf("TEST: test_group_has_empty_slot: test '%s' expected %d, got %d \n", test.name, test.expected_result, res);
            return -1;
        }
        free(group);
    }
    free(tests);

    return 0;
}

int test_is_empty_slot(void) {
    int tests_amount = 2;
    IsEmptySlotTest* tests = malloc(sizeof(IsEmptySlotTest) * tests_amount);

    // empty
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    tests[0].name = "empty";
    tests[0].testing_slot_idx = 4;
    tests[0].expected_result = 1;

    // not_empty
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    update_control_word(tests[1].group, 6, (unsigned char)82);
    tests[1].name = "not_empty";
    tests[1].testing_slot_idx = 6;
    tests[1].expected_result = 0;

    for (int i = 0; i < tests_amount; i++) {
        IsEmptySlotTest test = tests[i];
        Group* group = test.group;

        int res = is_empty_slot(group, test.testing_slot_idx);
        if (res != test.expected_result) {
            printf("TEST: test_is_empty_slot: test '%s' expected %d, got %d \n", test.name, test.expected_result, res);
            return -1;
        }
        free(group);
    }
    free(tests);

    return 0;
}

int test_is_dead_slot(void) {
    int tests_amount = 2;
    IsDeadSlotTest* tests = malloc(sizeof(IsDeadSlotTest) * tests_amount);

    // dead
    tests[0].group = calloc(1, sizeof(Group));
    init_control_word(tests[0].group);
    update_control_word(tests[0].group, 1, (unsigned char)254);
    tests[0].name = "dead";
    tests[0].testing_slot_idx = 1;
    tests[0].expected_result = 1;

    // not_dead
    tests[1].group = calloc(1, sizeof(Group));
    init_control_word(tests[1].group);
    tests[1].name = "not_dead";
    tests[1].testing_slot_idx = 5;
    tests[1].expected_result = 0;

    for (int i = 0; i < tests_amount; i++) {
        IsDeadSlotTest test = tests[i];
        Group* group = test.group;

        int res = is_dead_slot(group, test.testing_slot_idx);
        if (res != test.expected_result) {
            printf("TEST: test_is_dead_slot: test '%s' expected %d, got %d \n", test.name, test.expected_result, res);
            return -1;
        }
        free(group);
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